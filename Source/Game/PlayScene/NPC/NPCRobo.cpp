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

namespace
{
	// inline static
}

void NPCRobo::Start()
{
	transform.scale = Vec3::One() * 200.0f;

	objUIGiftRequestBox = GetScene().Instantiate<GiftRequestBox>();

	InitializeAI();
}

void NPCRobo::Update()
{
	transform.position.y = Get<TerrainSystem>().GetHeight(transform.position.x, transform.position.z);

	Get<Transform>(objUIGiftRequestBox).position = transform.position + Vec3::Up() * 1.5f;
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
	            "/今が昼であるか",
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
		            if (objTarget.IsEmpty())
		            {
			            return false;
		            }
		            return (posMoveTo - transform.position).Length() <= AI_CONFIG.NEARBY_DISTANCE;
	            },
	            0)
	        .Add(
	            "/自身の体力が低いか",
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
#pragma endregion

#pragma region 実行
	        .Add(
	            "/近くのハーベスタブルオブジェクトをターゲットにする",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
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
		            posMoveTo   = Vec3{ Random::GetRandom(AI_CONFIG.MAP_POSITION_MAX.x, AI_CONFIG.MAP_POSITION_MIN.x),
                                      0,
                                      Random::GetRandom(AI_CONFIG.MAP_POSITION_MAX.y, AI_CONFIG.MAP_POSITION_MIN.y) };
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
	            "/欲しいアイテムを木材にする",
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
	            "/欲しいアイテムをランダムに指定する",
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
		            if (objTarget.IsEmpty())
		            {
			            return false;
		            }
		            Vec3 dir           = (Get<Transform>(objTarget).position - transform.position).Normalize();
		            transform.rotation = Quaternion::FromEuler(Vec3::Up() * std::atan2f(dir.z, dir.x));
		            return true;
	            },
	            0)
	        .Add(
	            "/移動先に進む",
	            [&](const Mawn::CallCmdAST& node,
	                Mawn::IEvaluator& evaluator,
	                const Mawn::Config& config) -> Mawn::Value
	            {
		            transform.position += transform.Forward() * AI_CONFIG.MOVE_SPEED_PER_SEC * Get<DeltaTime>();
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

	//
	// #pragma region 条件分岐
	//	auto condIsDaytime = std::make_shared<AINodeCondition>(
	//	    "今が昼であるか",
	//	    [this]
	//	    {
	//		    if (objDayController.IsEmpty())
	//		    {
	//			    return false;
	//		    }
	//		    return Get<IAIReferenceDayController>(objDayController).IsDaytime();
	//	    });
	//
	//	auto condIsTargetNearby = std::make_shared<AINodeCondition>(
	//	    "ターゲットが近いか",
	//	    [this]
	//	    {
	//		    if (objTarget.IsEmpty())
	//		    {
	//			    return false;
	//		    }
	//		    return (Get<Transform>(objTarget).WorldPosition() - transform.position).Length() <=
	//		           AI_CONFIG.NEARBY_DISTANCE;
	//	    });
	//
	//	auto condIsLowHp = std::make_shared<AINodeCondition>(
	//	    "自身の体力が低いか",
	//	    [this]
	//	    {
	//		    return hp <= AI_CONFIG.LOW_HP_VALUE;
	//	    });
	//
	//	auto condCanPerceiveTarget = std::make_shared<AINodeCondition>(
	//	    "ターゲットを知覚できるか",
	//	    [this]
	//	    {
	//		    if (objTarget.IsEmpty())
	//		    {
	//			    return false;
	//		    }
	//		    return GemiMath::IsAngleWithinRadiansByCross3D(
	//		        (Get<Transform>(objTarget).WorldPosition() - transform.position).Normalize(),
	//		        transform.Forward(),
	//		        DirectX::XMConvertToRadians(AI_CONFIG.PERCEIVE_DEG));
	//	    });
	//	auto condElse = std::make_shared<AINodeCondition>(
	//	    "else",
	//	    [this]
	//	    {
	//		    return true;
	//	    });
	// #pragma endregion
	//
	// #pragma region 実行
	//	auto actSetTargetNearbyHarvestable = std::make_shared<AINodeAction>(
	//	    "近くのハーベスタブルオブジェクトをターゲットにする",
	//	    [this]
	//	    {
	//		    objTarget = Get<IAIReferenceHarvestableController>(objHarvestableController)
	//		                    .GetNearbyHarvestableObject(transform.position);
	//		    return AIResult_Yes;
	//	    });
	//
	//	auto actSetTargetNearbyPlayer = std::make_shared<AINodeAction>(
	//	    "近くのプレイヤーをターゲットにする",
	//	    [this]
	//	    {
	//		    objTarget = Get<IAIReferenceAllPlayers>(objAllPlayers).GetNearbyPlayerObject(transform.position);
	//		    return AIResult_Yes;
	//	    });
	//
	//	auto actSetTargetNearbyEnemy = std::make_shared<AINodeAction>(
	//	    "近くの敵をターゲットにする",
	//	    [this]
	//	    {
	//		    objTarget =
	// Get<IAIReferenceEnemyController>(objEnemyController).GetNearbyEnemyObject(transform.position); 		    return
	// AIResult_Yes;
	//	    });
	//
	//	auto actSetPositionMoveToRandom = std::make_shared<AINodeAction>(
	//	    "ランダムな場所を移動先にする",
	//	    [this]
	//	    {
	//		    posMoveTo   = Vec3{ Random::GetRandom(AI_CONFIG.MAP_POSITION_MAX.x, AI_CONFIG.MAP_POSITION_MIN.x),
	//                              0,
	//                              Random::GetRandom(AI_CONFIG.MAP_POSITION_MAX.y, AI_CONFIG.MAP_POSITION_MIN.y) };
	//		    posMoveTo.y = Get<TerrainSystem>().GetHeight(posMoveTo.x, posMoveTo.z);
	//		    return AIResult_Yes;
	//	    });
	//
	//	auto actSetPositionMoveToTarget = std::make_shared<AINodeAction>(
	//	    "ターゲットを移動先にする",
	//	    [this]
	//	    {
	//		    if (objTarget.IsEmpty())
	//		    {
	//			    return AIResult_No;  // スキップする
	//		    }
	//		    posMoveTo = Get<Transform>(objTarget).WorldPosition();
	//		    return AIResult_Yes;
	//	    });
	//
	//	auto actSetWantEmpty = std::make_shared<AINodeAction>(
	//	    "欲しいアイテムを空にする",
	//	    [this]
	//	    {
	//		    itemIdWant = EMPTY_ITEM_ID;
	//		    return AIResult_Yes;
	//	    });
	//
	//	auto actSetWantWood = std::make_shared<AINodeAction>(
	//	    "欲しいアイテムを木材にする",
	//	    [this]
	//	    {
	//		    itemIdWant = AI_CONFIG.ITEM_ID_WOOD;
	//		    return AIResult_Yes;
	//	    });
	//
	//	auto actSetWantRock = std::make_shared<AINodeAction>(
	//	    "欲しいアイテムを石にする",
	//	    [this]
	//	    {
	//		    itemIdWant = AI_CONFIG.ITEM_ID_ROCK;
	//		    return AIResult_Yes;
	//	    });
	//
	//	auto actSetWantRandom = std::make_shared<AINodeAction>(
	//	    "欲しいアイテムをランダムに指定する",
	//	    [this]
	//	    {
	//		    itemIdWant = Random::GetRandom(AI_CONFIG.ITEM_ID_MIN, AI_CONFIG.ITEM_ID_MAX);
	//		    return AIResult_Yes;
	//	    });
	//
	//	auto actLookAtMovePos = std::make_shared<AINodeAction>(
	//	    "移動先へ向く",
	//	    [this]
	//	    {
	//		    if (objTarget.IsEmpty())
	//		    {
	//			    return AIResult_No;
	//		    }
	//		    Vec3 dir           = (Get<Transform>(objTarget).position - transform.position).Normalize();
	//		    transform.rotation = Quaternion::FromEuler(Vec3::Up() * std::atan2f(dir.z, dir.x));
	//		    return AIResult_Yes;
	//	    });
	//
	//	auto actMoveToPos = std::make_shared<AINodeAction>(
	//	    "移動先に進む",
	//	    [this]
	//	    {
	//		    transform.position += transform.Forward() * AI_CONFIG.MOVE_SPEED_PER_SEC * Get<DeltaTime>();
	//		    return AIResult_Yes;
	//	    });
	// #pragma endregion
}

void NPCRobo::UpdateAI()
{
	Mawn::MawnScript::Execute(
	    testNPCSource,
	    Mawn::Config{
	        .useDebug             = true,
	        .isReadonly           = false,
	        .isHideFinishValue    = false,
	        .isDumpOnRuntimeError = true,
	        .utf8Mode             = true,
	        .commandBundles       = config.commandBundles,
	        .os                   = std::cout,
	        .is                   = std::cin,
	        .osDebug              = std::cout,
	    });
}
