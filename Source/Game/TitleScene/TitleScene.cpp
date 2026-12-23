#include "pch\pch.h"
#include "TitleScene.h"
#include <Game/Common/GameManager.h>
#include "WordJoinButton.h"
#include "WordInputPanel.h"
#include "TitleNetworkController.h"
#include "TitleLogo.h"
#include "TitleLogoStartGuide.h"
#include "TitlePageContlroller.h"
#include "TitleBGM.h"
#include "LobbyJoinErrorUI.h"
#include <Game/Common/Sky.h>
#include <../Resource/MAP/MAP.h>
#include <Game/Tool/DebugCamera.h>
#include <Game/PlayScene/HarvestableController.h>
#include <Game/PlayScene/NPC/NPCRobo.h>
#include <Game/PlayScene/Gift/GiftRequestBox.h>
#include "TitleCamera.h"
#include "BackgroundDayController.h"
#include <Base/Manager/FogManager.h>
#include "VirtualKeyboard.h"
#include <Game/Common/Canvas.h>

#include "../PlayScene/Preloader.h"

void TitleScene::Start()
{

	Instantiate<GameManager>();

	//// タイトルBGM
	// Instantiate<TitleBGM>();

	// Instantiate<TitleNetworkController>();
	//// Instantiate<TitleLogo>();
	//// Instantiate<TitleLogoStartGuide>();
	// Instantiate<TitlePageController>();

	// GameObject objWordInputPanel = Instantiate<WordInputPanel>();
	// Instantiate<WordJoinButton>(objWordInputPanel);

	// Instantiate<LobbyJoinErrorUI>();

	// Instantiate<Preloader>();

	//// 背景
	// GameObject objSky = Instantiate<Sky>();

	// Instantiate<MAP>(Instantiate<HarvestableController>());

	//// 背景専用の昼夜管理
	// Instantiate<BackgroundDayController>(objSky);

	//// 背景カメラ
	// Instantiate<TitleCamera>();

	// 仮想キーボード
	Instantiate<VirtualKeyboard>();
}