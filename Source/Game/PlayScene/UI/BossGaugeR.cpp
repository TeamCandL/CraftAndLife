#include "pch\pch.h"
#include "BossGaugeR.h"
#include "BossInfo.h"

void BossGaugeR::Start()
{
	BossInfo& bossInfo = Get<BossInfo>(objBossInfo);

	rateOfHp       = bossInfo.GetHpInfo().rateOfHp;
	previousHpRate = rateOfHp;

	transform.scale.x = 547 * rateOfHp;

	SetActive(false);
}

void BossGaugeR::Update()
{
	BossInfo& bossInfo = Get<BossInfo>(objBossInfo);

	SetActive(bossInfo.IsGaugeVisible());

	if (bossInfo.IsBossActive())
	{
		float currentHpRate = bossInfo.GetHpInfo().rateOfHp;

		if (currentHpRate < 0.0f)
			currentHpRate = 0.0f;

		if (currentHpRate > 1.0f)
			currentHpRate = 1.0f;

		// HPが減少した場合、遅延時間を設定
		if (currentHpRate < previousHpRate)
		{
			motionTimer = 0.7f;
		}

		// HPが回復した場合は即座に追従
		if (currentHpRate > rateOfHp)
		{
			rateOfHp = currentHpRate;
		}
		else
		{
			// 遅延時間が終了してからゲージを減少
			if (motionTimer > 0.0f)
			{
				motionTimer -= Get<DeltaTime>();

				if (motionTimer < 0.0f)
					motionTimer = 0.0f;
			}
			else
			{
				// 1秒あたり20%分の速度で減少
				rateOfHp -= 0.2f * Get<DeltaTime>();

				if (rateOfHp < currentHpRate)
					rateOfHp = currentHpRate;
			}
		}

		previousHpRate = currentHpRate;

		transform.scale.x = 547 * rateOfHp;
	}
	else
	{
		// ボス撃破後も赤いゲージを減らし続ける
		if (rateOfHp > 0.0f)
		{
			if (motionTimer > 0.0f)
			{
				motionTimer -= Get<DeltaTime>();

				if (motionTimer < 0.0f)
					motionTimer = 0.0f;
			}
			else
			{
				rateOfHp -= 0.2f * Get<DeltaTime>();

				if (rateOfHp < 0.0f)
					rateOfHp = 0.0f;
			}
		}

		transform.scale.x = 547 * rateOfHp;

		// 赤いゲージが0になったらUIを終了
		if (rateOfHp <= 0.0f)
		{
			bossInfo.HideGauge();
		}
	}
}
