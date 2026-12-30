#pragma once
#include <Game/Game.h>
#include "SeabirdRecordData.h"

struct SeabirdsControllerData
{
	SeabirdsControllerData(
	    const GameObject _objTarget) :
	    objTarget{ _objTarget }
	{
	}

	GameObject objTarget{};

	const fs::path recordingFileName{ "SeabirdRec2.dat" };  ///< 録画ファイル名
	std::vector<SeabirdRecordData> recordingData{};         ///< 録画データ
	std::vector<GameObject> objSeabirds{};                  ///< 海鳥オブジェクトたち
	float minGroundClearance{ 10.0f };                      ///< 上昇行動する地面との距離
	float targetBreakawayDistance{};                        ///< ターゲットから離れる行動をとる距離
};

struct SeabirdsController : ObjectBase<SeabirdsControllerData>
{
	using ObjectBase<SeabirdsControllerData>::ObjectBase;

	void Start() override;
	void Update() override;
};