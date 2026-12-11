#pragma once
#include <Game/Game.h>
#include "NPC/AI/IAIReferenceAllPlayers.h"

/// @brief プレイヤーの参照データ
struct AllPlayerRederenceData
{
	GameObject objOtherPlayerController{};  ///< 他プレイヤーのコントローラー
	GameObject objPlayer{};                 ///< プレイヤーオブジェクト
};

/// @brief 全プレイヤー取得用ゲームオブジェクト
struct AllPlayerRederence : ObjectBase<AllPlayerRederenceData>, IAIReferenceAllPlayers
{
	GameObject GetNearbyPlayerObject(const Vec3 position) override;
};
