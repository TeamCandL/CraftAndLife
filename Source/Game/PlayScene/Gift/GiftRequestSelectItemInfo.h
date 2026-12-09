#pragma once
#include <Game/Game.h>
#include "../ItemId.h"

/// @brief ギフトリクエストで表示するアイテムの情報
struct GiftRequestSelectItemInfo
{
	ItemId itemId{};  ///< アイテムのId
	int32_t count{};  ///< アイテム数
};
