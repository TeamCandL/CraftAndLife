#pragma once
#include <Game/Game.h>

struct PlaySceneUIControllerData
{
	PlaySceneUIControllerData(
	    GameObject objPlayer_,
	    GameObject objOtherPlayerController_,
	    GameObject objDayContloller_)
	{
		objDayContloller         = objDayContloller_;
		objPlayer                = objPlayer_;
		objOtherPlayerController = objOtherPlayerController_;
	};

	GameObject objDayContloller{};
	GameObject objTaskBackground{};
	GameObject objTaskText{};
	GameObject objBossInfo{};
	GameObject objMiniMap{};
	GameObject objOtherInfo{};
	GameObject objSelfInfo{};
	GameObject objMyGauge{};
	GameObject objGauge1{};
	GameObject objGauge2{};
	GameObject objGauge3{};
	GameObject objGauge4{};
	GameObject objMyName{};
	GameObject objName1{};
	GameObject objName2{};
	GameObject objName3{};
	GameObject objName4{};
	GameObject objBossName{};
	GameObject objBossHp{};
	GameObject objBossGaugeR{};
	GameObject objBossGauge{};
	GameObject objCraftUI{};
	GameObject objPlayerIcon2{};
	GameObject objPlayerIcon3{};
	GameObject objPlayerIcon4{};
	GameObject objPlayer{};
	GameObject objOtherPlayerController{};
	GameObject objChatTextLog{};
	GameObject objTutorialUI{};
	GameObject objReticleCircle{};
};

struct PlaySceneUIController : ObjectBase<PlaySceneUIControllerData>
{
	using ObjectBase<PlaySceneUIControllerData>::ObjectBase;

	void Start() override;

	void Update() override
	{
		/* UI updates handled by individual objects */
	}

	// BossInfoのGameObjectを取得
	GameObject GetBossInfoObject() const
	{
		return objBossInfo;
	}
};