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

	/// @brief 表示する
	virtual void Show() = 0;
	/// @brief 隠す
	virtual void Hide() = 0;
};
