#pragma once
#include <Game/Game.h>

/// @brief 敵の徘徊時のチェックポイントのデータ
struct EnemyCheckPointData
{
	EnemyCheckPointData() {}
	EnemyCheckPointData(
	    const Vec3 position_) :
	    transform{ position_ }
	{
	}

	Component<Transform> transform{};      ///< 座標系
	Component<RigidBody> rigidBody{};      ///< 剛体
	Component<StaticOBB> obb{};            ///< OBB当たり判定
	Component<OBBRenderer> obbRenderer{};  ///< OBB描画

	float angleX{};
	float angleY{};

	int animIndex{};  ///< アニメーションのインデクス

	Vec3 OBB_OFFSET{ 0.0f, 0.1f, 0.0f };  ///< OBBのオフセット(位置)
	const float OBB_SCALE{ 0.25f };       ///< OBBのスケール
};

/// @brief 敵の徘徊時のチェックポイント
struct EnemyCheckPoint : ObjectBase<EnemyCheckPointData>
{
	using ObjectBase<EnemyCheckPointData>::ObjectBase;

	/// @brief 開始処理
	void Start() override;

	/// @brief 更新処理
	void Update() override;

	Vec2 GetPositionVec2()
	{
		return { transform.position.x, transform.position.z };
	}
	Vec3 GetPositionVec3()
	{
		return transform.position;
	}
};