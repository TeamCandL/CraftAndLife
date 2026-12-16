#include "pch\\pch.h"
#include "BackgroundDayController.h"

#include <Game/Common/GameManager.h>
#include <Game/Common/Sky.h>
#include <Base/Manager/LightManager.h>
#include <Base/Manager/FogManager.h>

namespace
{
	constexpr float MAX_TIME = 180.0f;

	struct SkyAnimKey
	{
		float timeSec;
		Float4 skyParam;
	};

	struct LightAnimKey
	{
		float timeSec;
		Vec3 directionParam;
	};

	const std::vector<SkyAnimKey> SKY_KEYS{
		{ 0.0f, Float4{ 0.0f, 1.0f, 0.0f, 0.0f } },     { 80.0f, Float4{ 0.0f, 1.0f, 0.0f, 0.0f } },
		{ 85.0f, Float4{ 0.55f, 0.0f, 0.61f, 0.34f } }, { 90.0f, Float4{ 1.0f, 0.44f, 0.0f, 0.0f } },
		{ 170.0f, Float4{ 1.0f, 0.44f, 0.0f, 0.0f } },  { 175.0f, Float4{ 0.45f, 0.0f, 0.3f, 0.08f } },
		{ 180.0f, Float4{ 0.0f, 1.0f, 0.0f, 0.0f } },
	};

	const std::vector<LightAnimKey> LIGHT_KEYS{
		{ 0.0f, Vec3{ -2.1f, -1.0f, 0.0f } },   { 40.0f, Vec3{ 0.0f, -1.0f, 0.0f } },
		{ 80.0f, Vec3{ 2.1f, -1.0f, 0.0f } },   { 90.0f, Vec3{ 2.5f, -1.0f, 0.0f } },
		{ 90.0f, Vec3{ -2.5f, -1.0f, 0.0f } },  { 100.0f, Vec3{ -2.1f, -1.0f, 0.0f } },
		{ 140.0f, Vec3{ 0.0f, -1.0f, 0.0f } },  { 170.0f, Vec3{ 2.5f, -1.0f, 0.0f } },
		{ 170.0f, Vec3{ -2.5f, -1.0f, 0.0f } }, { 180.0f, Vec3{ -2.1f, -1.0f, 0.0f } },
	};
}  // namespace

void BackgroundDayController::Update()
{
	// 時間を進める
	const float DELTA_TIME = Get<DeltaTime>();

	GameManager::backgroundTimeSec += DELTA_TIME;

	if (GameManager::backgroundTimeSec >= MAX_TIME)
	{
		GameManager::backgroundTimeSec -= MAX_TIME;
	}

	const float CURRENT_TIME = GameManager::backgroundTimeSec;

	// 夜間だけ霧を暗くする
	const bool IS_NIGHT = CURRENT_TIME >= 90.0f && CURRENT_TIME < 170.0f;

	if (Data().isNight != IS_NIGHT)
	{
		Data().isNight = IS_NIGHT;

		if (IS_NIGHT)
		{
			// 夜：青みのある暗い霧
			Get<FogManager>().SetConfig(80.0f, 220.0f, Color{ 0.12f, 0.14f, 0.20f });
		}
		else
		{
			// 昼：現在の霧の色
			Get<FogManager>().SetConfig(80.0f, 220.0f, Color{ 0.6f, 0.7f, 0.8f });
		}
	}

	// 空の色を更新
	{
		auto itr = std::find_if(
		    SKY_KEYS.begin(),
		    SKY_KEYS.end(),
		    [CURRENT_TIME](const SkyAnimKey& _key)
		    {
			    return CURRENT_TIME <= _key.timeSec;
		    });

		if (itr != SKY_KEYS.end())
		{
			if (itr == SKY_KEYS.begin())
			{
				Get<Sky>(Data().objSky).Data().skyTime = itr->skyParam;
			}
			else
			{
				const SkyAnimKey& END   = *itr;
				const SkyAnimKey& BEGIN = *(itr - 1);

				const float RATIO = (CURRENT_TIME - BEGIN.timeSec) / (END.timeSec - BEGIN.timeSec);

				Get<Sky>(Data().objSky).Data().skyTime = Float4::Lerp(BEGIN.skyParam, END.skyParam, RATIO);
			}
		}
	}

	// 光源の方向を更新
	{
		auto itr = std::find_if(
		    LIGHT_KEYS.begin(),
		    LIGHT_KEYS.end(),
		    [CURRENT_TIME](const LightAnimKey& _key)
		    {
			    return CURRENT_TIME <= _key.timeSec;
		    });

		if (itr != LIGHT_KEYS.end())
		{
			if (itr == LIGHT_KEYS.begin())
			{
				Get<LightManager>().SetDirection(itr->directionParam);
			}
			else
			{
				const LightAnimKey& END   = *itr;
				const LightAnimKey& BEGIN = *(itr - 1);

				const float RATIO = (CURRENT_TIME - BEGIN.timeSec) / (END.timeSec - BEGIN.timeSec);

				Get<LightManager>().SetDirection(Mathf::Lerp(BEGIN.directionParam, END.directionParam, RATIO));
			}
		}
	}
}
