#include "pch\pch.h"
#include "PlayerGetUp.h"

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

	// 横たわる姿勢
	transformAnimator.animations["lying"] = {
		TransformAnimationKey{ 0.0f,
		                       Vec3{ -88.0f, 0.1f, -91.0f },
		                       Quaternion::FromEuler(Vec3{ -1.4f, 0.0f, 0.0f }),
		                       Vec3{ 1.0f, 1.0f, 1.0f } },
	};

	// 上半身だけ起き上がるアニメーション
	transformAnimator.animations["upperBodyRaise"] = {
		TransformAnimationKey{ 0.0f,
		                       Vec3{ -88.0f, 0.1f, -91.0f },
		                       Quaternion::FromEuler(Vec3{ -1.4f, 0.0f, 0.0f }),
		                       Vec3{ 1.0f, 1.0f, 1.0f } },
		TransformAnimationKey{ 0.2f,
		                       Vec3{ -88.0f, 0.1f, -91.0f },
		                       Quaternion::FromEuler(Vec3{ -1.0f, 0.0f, 0.0f }),
		                       Vec3{ 1.0f, 1.0f, 1.0f } },
		TransformAnimationKey{ 0.4f,
		                       Vec3{ -88.0f, 0.1f, -91.0f },
		                       Quaternion::FromEuler(Vec3{ -0.6f, 0.0f, 0.0f }),
		                       Vec3{ 1.0f, 1.0f, 1.0f } },
		TransformAnimationKey{ 0.6f,
		                       Vec3{ -88.0f, 0.1f, -91.0f },
		                       Quaternion::FromEuler(Vec3{ -0.2f, 0.0f, 0.0f }),
		                       Vec3{ 1.0f, 1.0f, 1.0f } },
		TransformAnimationKey{ 0.7f,
		                       Vec3{ -88.0f, 0.1f, -91.0f },
		                       Quaternion::FromEuler(Vec3{ 0.0f, 0.0f, 0.0f }),
		                       Vec3{ 1.0f, 1.0f, 1.0f } },
	};
}

void PlayerGetUp::Update(
    PlayerData& _playerData)
{
#ifdef USE_IMGUI
	ImGui::Begin("PlayerGetUp");
	ImGui::DragFloat3("offset", transform.position.v, 0.0001f);
#endif
	Vec3 angles = transform.rotation.ToEuler();
#ifdef USE_IMGUI
	ImGui::DragFloat3("angles", angles.v, DirectX::XM_PI / 180.0f);
#endif
	transform.rotation = Quaternion::FromEuler(angles);
}

void PlayerGetUp::Draw() {}

void PlayerGetUp::DrawShadowMap() {}
