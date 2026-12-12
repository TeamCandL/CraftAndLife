#include "pch\pch.h"
#include "SeabirdWarScene.h"
#include <Game/Common/GameManager.h>
#include <Game/Common/Sky.h>
#include <../Resource/MAP/MAP.h>
#include <Game/PlayScene/HarvestableController.h>
#include <Game/PlayScene/NPC/NPCRobo.h>
#include <Game/PlayScene/Seabirds/SeabirdsController.h>
#include "SeabirdPlayer.h"
#include <Game/Tool/DebugCamera.h>

void SeabirdWarScene::Start()
{
	Instantiate<GameManager>();
	Instantiate<Sky>();
	Instantiate<MAP>(Instantiate<HarvestableController>());
	GameObject objNPCRobo = Instantiate<NPCRobo>();

	Instantiate<DebugCamera>();
	// Instantiate<SeabirdPlayer>(objNPCRobo);
	Instantiate<SeabirdsController>(objNPCRobo);
}
