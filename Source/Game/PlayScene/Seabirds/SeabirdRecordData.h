#pragma once
#include <Game/Game.h>
#include "SeabirdInputData.h"

/// @brief 録画データ
struct SeabirdRecordData
{
	SeabirdInputData input{};  ///< 入力データ
	float flightHeight{};      ///< 地面との距離
	float distanceToTarget{};  ///< ターゲットまでの距離
};
