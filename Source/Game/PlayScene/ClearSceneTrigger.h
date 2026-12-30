#pragma once
#include <Game/Game.h>

struct ClearSceneTriggerData
{
	ClearSceneTriggerData(
	    GameObject _objDayController,
	    GameObject _objClearFade,
	    GameObject _objNetworkActorServer,
	    GameObject _objPlaySceneUIController) :
	    objDayController{ _objDayController },
	    objClearFade{ _objClearFade },
	    objNetworkActorServer{ _objNetworkActorServer },
	    objPlaySceneUIController{ _objPlaySceneUIController }
	{
	}

	GameObject objDayController{};
	GameObject objClearFade{};
	GameObject objNetworkActorServer{};
	GameObject objPlaySceneUIController{};

	float enterHoldTime{ 0.0f };
	float backspaceHoldTime{ 0.0f };

	static constexpr float HOLD_TIME = 5.0f;
};

struct ClearSceneTrigger : ObjectBase<ClearSceneTriggerData>
{
	using ObjectBase<ClearSceneTriggerData>::ObjectBase;

	void Update() override;
};