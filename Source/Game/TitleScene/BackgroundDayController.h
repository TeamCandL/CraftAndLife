#pragma once
#include <Game/Game.h>

struct BackgroundDayControllerData
{
	explicit BackgroundDayControllerData(
	    GameObject _objSky) :
	    objSky{ _objSky }
	{
	}

	GameObject objSky{};
	float currentTimeSec{};

	bool isNight{};
};

struct BackgroundDayController : cha::ObjectBase<BackgroundDayControllerData>
{
	using cha::ObjectBase<BackgroundDayControllerData>::ObjectBase;

	void Update() override;
};