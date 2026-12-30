#include "pch\pch.h"
#include "BossGauge.h"
#include "BossInfo.h"

void BossGauge::Start()
{
	BossInfo& bossInfo = Get<BossInfo>(objBossInfo);
	rateOfHp           = bossInfo.GetHpInfo().rateOfHp;

	SetActive(false);
}

void BossGauge::Update()
{
	BossInfo& bossInfo = Get<BossInfo>(objBossInfo);

	SetActive(bossInfo.IsGaugeVisible());

	if (bossInfo.IsBossActive())
	{
		float hpRate = bossInfo.GetHpInfo().rateOfHp;

		if (hpRate < 0.0f)
			hpRate = 0.0f;

		if (hpRate > 1.0f)
			hpRate = 1.0f;

		// HPゲージを滑らかに変化させる
		float speed = 5.0f;
		float t     = speed * Get<DeltaTime>();

		if (t > 1.0f)
			t = 1.0f;

		rateOfHp += (hpRate - rateOfHp) * t;

		if (abs(hpRate - rateOfHp) < 0.001f)
			rateOfHp = hpRate;

		transform.scale.x = 547 * rateOfHp;
	}
	else
	{
		rateOfHp          = 0.0f;
		transform.scale.x = 0.0f;
	}
}
