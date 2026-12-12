#pragma once
#include <Game/Game.h>

/// @brief 海鳥入力データ
struct SeabirdInputData
{
	bool onFire{};           ///< 射撃イベント
	bool pressedToward{};    ///< ターゲットへ回頭する
	bool pressedAway{};      ///< ターゲットと逆方向へ回頭する
	Vec2 pressedRotation{};  ///< 回転追加トルク
};
