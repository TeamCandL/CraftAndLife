#pragma once
#include <Game/Game.h>

/// @brief 海鳥が撃つ弾のデータ
struct SeabirdBulletData
{
	SeabirdBulletData(
	    const Vec3 _position,
	    const Vec3 _velocity) :
	    velocity{ _velocity }
	{
		transform.position = _position;
	}

	Resource<Shader> shader{ "Shader/Unlit.hlsl" };                       ///< シェーダ
	Resource<Model> model{ "Model/SimpleSphere/SimpleSphere.fbx" };       ///< モデル
	Component<Transform> transform{ Vec3::Zero(), Vec3::One() * 20.0f };  ///< 座標系

	float gravity{ 5.8f };  ///< 重力加速度
	Vec3 velocity{};        ///< 速度
};

/// @brief 海鳥が撃つ
struct SeabirdBullet : ObjectBase<SeabirdBulletData>
{
	using ObjectBase<SeabirdBulletData>::ObjectBase;

	/// @brief 更新処理
	void Update() override;
	/// @brief 描画処理
	void Draw() override;
};
