#pragma once
#include <Game/Game.h>

/// @brief ミニマップのアイコンインタフェース
class IMiniMapIcon
{
  public:
	/// @brief コンストラクタ
	IMiniMapIcon() = default;
	/// @brief ですとらくた
	virtual ~IMiniMapIcon() = default;

	/// @brief UI座標系を取得する
	///
	/// @return UI座標系
	// virtual UITransform& GetTransform() = 0;
};
