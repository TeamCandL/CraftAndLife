#include "pch\pch.h"
#include "NPCRobo.h"
#include <Game/PlayScene/TerrainSystem.h>
#include "AI/IAIReferenceDayController.h"
#include "AI/IAIReferenceEnemyController.h"
#include "AI/IAIReferenceHarvestableController.h"
#include "AI/IAIReferenceAllPlayers.h"
#include "AI/IAIReferencePlayer.h"
#include "../Gift/GiftRequestBox.h"
#include <gemilib/gemimath.h>
#include <shigaLibrary/SgRandom.h>
#include <Game/PlayScene/DebugPoint.h>
#include <Game/System/RaycastSystem.h>
#include <Game/PlayScene/PlayScene.h>
#include <Game/Common/Sea.h>

namespace
{
	// inline static
}

void NPCRobo::Start()
{
	transform.scale = Vec3::One() * 200.0f;

	obb.offset = OBB_OFFSET;
	obb.scale  = Vec3::One() * OBB_SCALE;

	objUIGiftRequestBox = GetScene().Instantiate<GiftRequestBox>();

	objDebugPoint = GetScene().Instantiate<DebugPoint>();

	posMoveTo = { 20, 3, 0 };

	InitializeAI();
}

void NPCRobo::Update()
{
	UpdateAI();

	Get<Transform>(objUIGiftRequestBox).position = transform.position + Vec3::Up() * 1.5f;

	if (!objDebugPoint.IsEmpty())
	{
		Get<Transform>(objDebugPoint).position = posMoveTo;
	}

	Get<Sea>(GetScene<PlayScene>().objSea)
	    .AddWaveSource({
	        .position = transform.position,
	        .radius   = 0.5f,
	        .velocity = -0.01f,
	    });
}

void NPCRobo::Draw()
{
	Get<Dx11Manager>().SetShader(shader);
	Get<Dx11Manager>().SetMaterial(transform.GetMaterial());

#ifdef _DEBUG
	ImGui::Begin("NPC-Draw");
	float animTime = model.Get().currentAnimTime;
	ImGui::DragFloat("currentAnimTime", &animTime, 0.0001f);
	ImGui::DragFloat("playSpeed", &animPlaySpeed, 0.0001f);
	model.Get().SetCurrentAnimTime(animTime);

	ImGui::DragInt("animIndex", &animIndex);
	ImGui::End();
#endif
	// Get<DeltaTime>() * animSpeed * 0.0001f
	model.Get().Draw(Get<DeltaTime>() * animPlaySpeed, animIndex);

	const auto& subParts{ model.Get().subParts };

	for (const auto& parts : subParts)
	{
		Get<Dx11Manager>().SetSurface(parts.mesh);
		Get<Dx11Manager>().SetMaterial(parts.material);
		Get<Dx11Manager>().SetMaterial(parts.transformMaterial);
		Get<Dx11Manager>().Draw();
	}
}

void NPCRobo::InitializeAI()
{
	using namespace Mawn;

	commandBundles =
	    Mawn::CommandBundlesBuilder::Make()
	        .Add(
	            "/println",
	            [](const Mawn::CallCmdAST& node, Mawn::IEvaluator& evaluator, const Mawn::Config& config) -> Mawn::Value
	            {
		            Value val = evaluator.Evaluate(node.args[0]);
		            std::visit(
		                Overloaded{ [&](double d)
		                            {
			                            config.os << evaluator.FormatCleanDouble(d) << std::endl;
		                            },
		                            [&](bool b)
		                            {
			                            config.os << (b ? "true" : "false") << std::endl;
		                            },
		                            [&](std::string s)
		                            {
			                            config.os << s << std::endl;
		                            },
		                            [&](Ptr p)
		                            {
			                            if (evaluator.IsObjectPtr(p))
			                            {
				                            config.os << "[ObjectPtr: " << evaluator.GetRawIndex(p) << "]" << std::endl;
			                            }
			                            else
			                            {
				                            config.os << "[LamdaPtr: " << evaluator.GetRawIndex(p) << "]" << std::endl;
			                            }
		                            } },
		                val);
		            return 0.0;
	            },
	            1)
#pragma region 条件分岐
	        .Add(
	            "/今が昼である",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            if (objDayController.IsEmpty())
		            {
			            return false;
		            }
		            return Get<IAIReferenceDayController>(objDayController).IsDaytime();
	            },
	            0)
	        .Add(
	            "/ターゲットが近い",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            if (objTarget.IsEmpty())
		            {
			            return false;
		            }
		            return (Get<Transform>(objTarget).WorldPosition() - transform.position).Length() <=
		                   AI_CONFIG.NEARBY_DISTANCE;
	            },
	            0)
	        .Add(
	            "/移動先が近い",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            Vec2 posMoveTo2D  = { posMoveTo.x, posMoveTo.z };
		            Vec2 posCurrent2D = { transform.position.x, transform.position.z };
		            return (posMoveTo2D - posCurrent2D).Length() <= AI_CONFIG.NEARBY_DISTANCE;
	            },
	            0)
	        .Add(
	            "/hpが少ない状態である",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            return hp <= AI_CONFIG.LOW_HP_VALUE;
	            },
	            0)
	        .Add(
	            "/ターゲットを知覚できるか",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            if (objTarget.IsEmpty())
		            {
			            return false;
		            }
		            return GemiMath::IsAngleWithinRadiansByCross3D(
		                (Get<Transform>(objTarget).WorldPosition() - transform.position).Normalize(),
		                transform.Forward(),
		                DirectX::XMConvertToRadians(AI_CONFIG.PERCEIVE_DEG));
	            },
	            0)
	        .Add(
	            "/正面にオブジェクトがある",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            return Get<RaycastSystem>().Raycast(
		                transform.position + Vec3::Up() * AI_CONFIG.EYE_OFFSET,
		                transform.Forward(),
		                AI_CONFIG.JUMP_THRESHOLD_DISTANCE,
		                { this->ToGameObject() });
	            },
	            0)
#pragma endregion

#pragma region 実行
	        .Add(
	            "/近くのハーベスタブルオブジェクトをターゲットにする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            if (objHarvestableController.IsEmpty())
		            {
			            return false;
		            }
		            objTarget = Get<IAIReferenceHarvestableController>(objHarvestableController)
		                            .GetNearbyHarvestableObject(transform.position);
		            return true;
	            },
	            0)
	        .Add(
	            "/近くのプレイヤーをターゲットにする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            if (objAllPlayers.IsEmpty())
		            {
			            return false;
		            }
		            objTarget = Get<IAIReferenceAllPlayers>(objAllPlayers).GetNearbyPlayerObject(transform.position);
		            return true;
	            },
	            0)
	        .Add(
	            "/近くの敵をターゲットにする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            if (objEnemyController.IsEmpty())
		            {
			            return false;
		            }
		            objTarget =
		                Get<IAIReferenceEnemyController>(objEnemyController).GetNearbyEnemyObject(transform.position);
		            return true;
	            },
	            0)
	        .Add(
	            "/ランダムな場所を移動先にする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            posMoveTo   = Vec3{ Random::GetRandom(AI_CONFIG.MAP_POSITION_MIN.x, AI_CONFIG.MAP_POSITION_MAX.x),
                                      0,
                                      Random::GetRandom(AI_CONFIG.MAP_POSITION_MIN.y, AI_CONFIG.MAP_POSITION_MAX.y) };
		            posMoveTo.y = Get<TerrainSystem>().GetHeight(posMoveTo.x, posMoveTo.z);

		            return true;
	            },
	            0)
	        .Add(
	            "/ターゲットを移動先にする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            if (objTarget.IsEmpty())
		            {
			            return false;  // スキップする
		            }
		            posMoveTo = Get<Transform>(objTarget).WorldPosition();
		            return true;
	            },
	            0)
	        .Add(
	            "/欲しいアイテムを空にする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            itemIdWant = EMPTY_ITEM_ID;
		            return true;
	            },
	            0)
	        .Add(
	            "/欲しいアイテムを木にする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            itemIdWant = AI_CONFIG.ITEM_ID_WOOD;
		            return true;
	            },
	            0)
	        .Add(
	            "/欲しいアイテムを石にする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            itemIdWant = AI_CONFIG.ITEM_ID_ROCK;
		            return true;
	            },
	            0)
	        .Add(
	            "/欲しいアイテムをランダムにする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            itemIdWant = Random::GetRandom(AI_CONFIG.ITEM_ID_MIN, AI_CONFIG.ITEM_ID_MAX);
		            return true;
	            },
	            0)
	        .Add(
	            "/移動先へ向く",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            Vec3 selfFwd = transform.Forward();
		            selfFwd.y    = 0.0f;

		            Vec3 dir = posMoveTo - transform.position;
		            dir.y    = 0.0f;

		            // 現在の方向とプレイヤーまでの方向ベクトルから回転角度を求める
		            Vec3 crossed = DirectX::XMVector3Cross(selfFwd, dir);
		            rotationTorque += crossed.y * 0.001f;

		            // 回転をかける
		            Vec3 angles        = transform.rotation.ToEuler();
		            angles.y           = rotationTorque;
		            transform.rotation = Quaternion::FromEuler(angles);

		            return true;
	            },
	            0)
	        .Add(
	            "/移動先に進む",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            character.Move(transform.Forward() * AI_CONFIG.MOVE_SPEED_PER_SEC);
		            return true;
	            },
	            0)
	        .Add(
	            "/ジャンプする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            character.Jump(AI_CONFIG.JUMP_HEIGHT);
		            return true;
	            },
	            0)
#pragma endregion
	        .Build();

	fs::path fileName{ "Script/AI/TestNPC.mon" };
	if (!fs::is_regular_file(fileName))
	{
		config.osDebug << std::format("指定のファイルが存在しません: {}", fileName.string()) << std::endl;
		return;
	}

	std::ifstream ifs{ fileName };
	if (!ifs || !ifs.is_open())
	{
		config.osDebug << std::format("ファイルを開けませんでした: {}", fileName.string()) << std::endl;
		return;
	}

	std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
	testNPCSource = content;
}

void NPCRobo::UpdateAI()
{
	FunctionOStream fos{ [](std::string_view sv)
		                 {
		                     VCU_LOGP("{}", sv);
		                 } };

	Mawn::MawnScript::Execute(
	    testNPCSource,
	    Mawn::Config{
	        .useDebug             = false,
	        .isReadonly           = false,
	        .isHideFinishValue    = false,
	        .isDumpOnRuntimeError = true,
	        .utf8Mode             = true,
	        .commandBundles       = commandBundles,
	        .os                   = fos,
	        .is                   = std::cin,
	        .osDebug              = fos,
	    });
}
