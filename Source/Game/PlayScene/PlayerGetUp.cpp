#include "pch\pch.h"
#include "PlayerGetUp.h"
#include "Player.h"

void PlayerGetUp::Start()
{
	///
	/// 横たわる
	/// offset -88.0, 0.1,-91.0
	/// angles -1.4, 0.245, -0.359
	///
	/// animindex 25　上半身だけ起き上がる
	/// offset -88.0, 0.1, -91.0
	///
	/// animindex 26 上半身起き上がった状態で右に首振り
	/// animindex 27 上半身起きあがった状態で左に首振り
	///
	/// この後に立つまでをいったん
	///
	/// 横たわりはlyingで上半身だけ起き上がるのはupperBodyRaiseでアニメーションを作り頭上げるのをanimtypeで作り、上半身起きるまでまずやる
	///

	// transform.scale = Vec3::One() * 200.0f;
	phase = GetUpPhase::None;
}

void PlayerGetUp::Update(
    PlayerData& _playerData)
{
	// #ifdef USE_IMGUI
	//	ImGui::Begin("PlayerGetUp");
	//	ImGui::DragFloat3("offset", transform.position.v, 0.0001f);
	// #endif
	// Vec3 angles = transform.rotation.ToEuler();
	// #ifdef USE_IMGUI
	//	ImGui::DragFloat3("angles", angles.v, DirectX::XM_PI / 180.0f);
	// #endif
	// transform.rotation = Quaternion::FromEuler(angles);
	// #ifdef USE_IMGUI
	//	if (ImGui::Button("出力"))
	//	{
	//		fs::path filePath{ "./animDump.txt" };
	//		std::ofstream ofs{ filePath, std::ios::app };
	//		if (ofs)
	//		{
	//			ofs << std::format(
	//			           "TransformAnimationKey{{ 0.0f, Vec3{{ {:f}f, {:f}f, {:f}f }}, Quaternion::FromEuler(Vec3{{ "
	//			           "{:f}f, {:f}f, "
	//			           "{:f}f }}), Vec3{{ "
	//			           "{:f}f, {:f}f, "
	//			           "{:f}f }} }}",
	//			           transform.position.x,
	//			           transform.position.y,
	//			           transform.position.z,
	//			           angles.x,
	//			           angles.y,
	//			           angles.z,
	//			           transform.scale.x,
	//			           transform.scale.y,
	//			           transform.scale.z)
	//			    << std::endl;
	//			/*ofs << std::format(
	//			           "TransformAnimationKey{ Vec3{{ {}, {}, {} }}, Quaternion::From(Vec3{{ {}, {}, {} }}), Vec3{{
	//"
	//			           "{}, {}, "
	//			           "{} }} }",
	//			           transform.position.x,
	//			           transform.position.y,
	//			           transform.position.z,
	//			           angles.x,
	//			           angles.y,
	//			           angles.z,
	//			           transform.scale.x,
	//			           transform.scale.y,
	//			           transform.scale.z)
	//			    << std::endl;*/
	//		}
	//		ofs.close();
	//	}
	//
	//	if (ImGui::Button(isAnimPreviewingDebug ? "アニメーション設定終了" : "アニメーション設定する"))
	//	{
	//		isAnimPreviewingDebug = !isAnimPreviewingDebug;
	//
	//		if (isAnimPreviewingDebug)
	//		{
	//			transformAnimator.playAnimation = "";
	//		}
	//		else
	//		{
	//			// transformAnimator.playAnimation = "idle";
	//		}
	//	}
	//
	//	ImGui::End();
	//
	// #endif  // USE_IMGUI
	//	if (isAnimPreviewingDebug)
	//	{
	//		transformAnimator.playAnimation = "";
	//		return;  // アニメーションプレビューデバッグ中なら無視
	//	}

	if (Get<InputSystem>().GetKeyDown(KeyCode::U))
	{
		isGetUpPlaying = true;
		phase          = GetUpPhase::UpperBodyRaise;

		headElapsedTime = 0.0f;
		isHeadAnimation = false;
		isSetAnimTime   = false;
	}
	if (isGetUpPlaying)
	{
		GetUpAnimation(_playerData);
	}
	else
	{
		// まだ起き上がる工程が始まっていない場合は横たわる姿勢を維持する
		SetLyingPose(_playerData);
	}
}

void PlayerGetUp::Draw()
{
	// Get<Dx11Manager>().SetShader(shader);
	// Get<Dx11Manager>().SetMaterial(transform.GetMaterial());

	// const auto& subParts[hModel.Get().subPart];
	// for (const auto& parts : subParts)
	//{
	//	Get<Dx11Manager>().SetSurface(parts.mesh);
	//	Get<Dx11Manager>().SetMaterial(parts.material);
	//	Get<Dx11Manager>().SetMaterial(parts.transform);
	//	Get<Dx11Manager>().Draw();
	// }
}

void PlayerGetUp::DrawShadowMap()
{
	// if (hModel.IsNull())
	//{
	//	return;
	// }

	// Get<Dx11Manager>().SetShader(shadowShader);
	// Get<Dx11Manager>().SetMaterial(transform.GetMaterial());

	// const auto& subParts{ hModel.Get().subParts };
	// for (const auto& parts : subParts)
	//{
	//	Get<Dx11Manager>().SetSurface(parts.mesh);
	//	Get<Dx11Manager>().SetMaterial(parts.material);
	//	Get<Dx11Manager>().SetMaterial(parts.transformMaterial);
	//	Get<Dx11Manager>().Draw();
	// }
}

void PlayerGetUp::RegisterAnimation(
    PlayerData& _playerData)
{
	auto& transformAnimator = _playerData.transformAnimator;
	// 横たわる姿勢
	transformAnimator.animations["lying"] = {
		TransformAnimationKey{ 0.0f,
		                       Vec3{ -88.0f, 0.1f, -91.0f },
		                       Quaternion::FromEuler(Vec3{ -1.4f, 0.0f, 0.0f }),
		                       Vec3{ 200.0f, 200.0f, 200.0f } },
	};

	// 上半身だけ起き上がるアニメーション
	// transformAnimator.animations["upperBodyRaise"] = {
	//	TransformAnimationKey{ 0.0f,
	//	                       Vec3{ -88.0f, 0.1f, -91.0f },
	//	                       Quaternion::FromEuler(Vec3{ -1.4f, 0.0f, 0.0f }),
	//	                       Vec3{ 1.0f, 1.0f, 1.0f } },
	//	TransformAnimationKey{ 0.2f,
	//	                       Vec3{ -88.0f, 0.1f, -91.0f },
	//	                       Quaternion::FromEuler(Vec3{ -1.0f, 0.0f, 0.0f }),
	//	                       Vec3{ 1.0f, 1.0f, 1.0f } },
	//	TransformAnimationKey{ 0.4f,
	//	                       Vec3{ -88.0f, 0.1f, -91.0f },
	//	                       Quaternion::FromEuler(Vec3{ -0.6f, 0.0f, 0.0f }),
	//	                       Vec3{ 1.0f, 1.0f, 1.0f } },
	//	TransformAnimationKey{ 0.6f,
	//	                       Vec3{ -88.0f, 0.1f, -91.0f },
	//	                       Quaternion::FromEuler(Vec3{ -0.2f, 0.0f, 0.0f }),
	//	                       Vec3{ 1.0f, 1.0f, 1.0f } },
	//	TransformAnimationKey{ 0.7f,
	//	                       Vec3{ -88.0f, 0.1f, -91.0f },
	//	                       Quaternion::FromEuler(Vec3{ 0.0f, 0.0f, 0.0f }),
	//	                       Vec3{ 1.0f, 1.0f, 1.0f } },
	//};
}

void PlayerGetUp::GetUpAnimation(
    PlayerData& _playerData)
{
	switch (phase)
	{
	case GetUpPhase::None:
		SetLyingPose(_playerData);
		break;
	case GetUpPhase::UpperBodyRaise:
		UpdateTurnHead(_playerData);
		UpdateUpperBodyRaise(_playerData);
		break;
	case GetUpPhase::Complete:
	default:
		break;
	}
}

void PlayerGetUp::SetLyingPose(
    PlayerData& _playerData)
{
	auto& animator = _playerData.transformAnimator;

	if (animator.playAnimation == "lying")
	{
		return;
	}

	// _playerData.transform.scale = Vec3::One() * 200.0f;
	animator.playingTimeSec = 0.0f;
	animator.playAnimation  = "lying";
}

void PlayerGetUp::UpdateTurnHead(
    PlayerData& _playerData)
{
	// アニメーションの時間は0.3～0.5まで
	//  頭のアニメーション開始まで待機
	headElapsedTime += Get<DeltaTime>();

	if (!isHeadAnimation && headElapsedTime >= 0.2f)
	{
		_playerData.animIndex = PlayerAnimType_Yes;
		_playerData.animSpeed = 0.5f;

		isHeadAnimation = true;
		isSetAnimTime   = true;
		startAnimTime   = HEAD_START_TIME;
	}
}

void PlayerGetUp::UpdateUpperBodyRaise(
    PlayerData& _playerData)
{
}
