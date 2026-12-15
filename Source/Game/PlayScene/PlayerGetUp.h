#pragma once
#include <Game/Game.h>

struct PlayerData;

/// @brief プレイヤーが起き上がるデータ
struct PlayerGetUpData
{
	PlayerGetUpData(
	    const GameObject _objPlayer) :
	    transform{ _objPlayer }
	{
	}

	Resource<Shader> shader{ "Shader/Unlit.hlsl" };
	Resource<Shader> shadowShader{ "Shader/ShadowMap.hlsl" };

	Component<Transform> transform{};
	Component<TransformAnimator> transformAnimator{};

	bool isAnimPreviewingDebug{ false };

	bool isAnimation{ false };  ///< アニメーション中か
};

/// @brief プレイヤーが起き上がる処理
struct PlayerGetUp : ObjectBase<PlayerGetUpData>
{
	using ObjectBase<PlayerGetUpData>::ObjectBase;

	/// @brief 更新処理
	void Start() override;

	/// @brief 更新処理
	/// @param _playerData プレイヤーのデータ
	void Update(PlayerData& _playerData);

	/// @brief 描画処理
	void Draw() override;

	/// @brief
	void DrawShadowMap() override;
};
