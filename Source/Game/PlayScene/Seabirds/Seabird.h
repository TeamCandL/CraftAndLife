#pragma once
#include <Game/Game.h>
#include "SeabirdInputData.h"

/// @brief 海鳥のデータ
struct SeabirdData
{
	SeabirdData(
	    const Vec3 _position,
	    const uint32_t _frame = 0) :
	    frame{ _frame }
	{
		transform.position = _position;
	}

	Resource<Shader> shader{ "Shader/UnlitFbx.hlsl",
		                     RasterizerConfig{ .cullMode = D3D11_CULL_FRONT } };  ///< 描画用シェーダ
	Resource<Shader> shadowShader{ "Shader/ShadowMap.hlsl" };                     ///< 影用シェーダ
	Resource<Model> model{ "Model/Bird/Bird.fbx" };                               ///< モデル

	Component<Transform> transform{ Vec3::Zero(), Quaternion::Identity(), Vec3::One() * 30.0f };  ///< 座標系

	float flightHeight{};      ///< 地面からの距離
	float distanceToTarget{};  ///< ターゲットまでの距離
	uint32_t frame{};          ///< 再生フレーム

	GameObject objTarget{};  ///< 標的にするオブジェクト

	inline static const struct
	{
		const float MOVE_SPEED_PER_SEC{ 10.0f };  ///< 速度
		const float ROTATION_SPEED_PER_SEC{ 60.0f * (DirectX::XM_PI / 180.0f) };
		const float ROTATION_ROLL_SPEED_PER_SEC{ 90.0f * (DirectX::XM_PI / 180.0f) };
		const float MAX_FIRE_ANGLE_RAD{ 0.261799f };  // 例: 約15度（ラジアン）
		const float MIN_FIRE_DOT{ std::cos(MAX_FIRE_ANGLE_RAD) };
		const float SLERP_RATIO{ 0.01f };
		const float SLERP_RATIO_AUTO_ROLL{ 0.7f };
	} CONFIG{};
};

/// @brief 海鳥
struct Seabird : ObjectBase<SeabirdData>
{
	using ObjectBase<SeabirdData>::ObjectBase;

	/// @brief 標的オブジェクトを設定する
	/// @param _objTarget 標的オブジェクト
	void SetTarget(
	    const GameObject _objTarget)
	{
		objTarget = _objTarget;
	}

	/// @brief 更新処理
	void Update() override;

	/// @brief 入力データを更新する
	/// @param _data 入力データ
	void UpdateInput(const SeabirdInputData& _data);

	/// @brief 上昇移動
	void UpMove();

	/// @brief 描画処理
	void Draw() override;

	/// @brief シャドウマップの描画処理
	void DrawShadowMap() override;

	/// @brief 射撃する
	void Fire();
};
