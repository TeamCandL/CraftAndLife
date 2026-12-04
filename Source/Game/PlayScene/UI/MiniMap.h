#pragma once
#include <Game/Game.h>

/// @brief ミニマップオブジェクトのデータ
struct MiniMapData
{
	std::vector<GameObject> objIcons{};  ///< アイコンオブジェクトたち
	Vec2 centerPosition{ 1746, 174 };    ///< 中心座標
	size_t index{};
};

/// @brief ミニマップオブジェクト
struct MiniMap : ObjectBase<MiniMapData>
{
	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;
};
