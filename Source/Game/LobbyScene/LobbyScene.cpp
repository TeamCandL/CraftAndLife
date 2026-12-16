#include "LobbyScene.h"
#include <Game/Common/GameManager.h>
#include "LobbyPlayerRoleSelectButton.h"
#include "LobbyReadyButton.h"
#include "MemberList.h"
#include "LobbyNetworkController.h"
#include "LobbyUI.h"

#include <Game/Common/Sky.h>
#include <../Resource/MAP/MAP.h>
#include <Game/PlayScene/HarvestableController.h>
#include <Game/TitleScene/TitleCamera.h>
#include <Game/TitleScene/BackgroundDayController.h>
#include <Base/Manager/FogManager.h>

void LobbyScene::Start()
{
	cha::ManagerRegistry::Ref<cha::FogManager>().SetEnabled(false);

	Instantiate<GameManager>();

	Instantiate<LobbyReadyButton>();
	GameObject objRoleSelectButton = Instantiate<LobbyPlayerRoleSelectButton>();
	Instantiate<LobbyUI>(objRoleSelectButton);
	// GameObject objMemberList = Instantiate<MemberList>();
	Instantiate<LobbyNetworkController>();  //(objMemberList);

	// タイトルと同じ背景を生成
	GameObject objSky = Instantiate<Sky>();

	Instantiate<MAP>(Instantiate<HarvestableController>());

	// 背景専用の昼夜管理
	Instantiate<BackgroundDayController>(objSky);

	// 背景カメラ
	Instantiate<TitleCamera>();
}