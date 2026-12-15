#pragma once
#include <Game/Game.h>

struct PlayerData;

/// @brief プレイヤーの手持ちのデータ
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
};

/// @brief プレイヤーの手持ち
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
