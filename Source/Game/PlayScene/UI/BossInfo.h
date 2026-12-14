#pragma once
#include <Game/Game.h>

/// @brief ボスのHP情報
struct HpInfo
{
	int32_t maxHP{};
	int32_t hp{};
	float rateOfHp{};
};

/// @brief ボスHPバーのデータ
struct BossInfoData
{
	Resource<Texture> texture{ "Image/UI/Boss_info.png" };
	Resource<ResourceType::Audio> bossBGM{ "BGM_SE/Boss.mp3" };
	Resource<ResourceType::Audio> bossDefeatBGM{ "BGM_SE/Defeat The Boss.mp3" };

	Component<UITransform> transform{ Vec2{ 657, 0 }, Vec2{ 577, 100 } };
	Component<UIImage> image{ texture };

	GameObject objBoss{};
	int32_t bossEnemyId{ -1 };
	HpInfo hpInfo{};
	bool isBossActive{ false };
	bool isGaugeVisible{ false };

	// ボスを撃破したか
	bool isBossDefeated{ false };
};

struct BossInfo : ObjectBase<BossInfoData>
{
	void Start() override;
	void Update() override;
	void SetBoss(GameObject objBoss_);
	void SetBoss(int32_t enemyId, int32_t maxHP);

	bool IsBossActive() const
	{
		return isBossActive;
	}
	bool IsBossDefeated() const
	{
		return isBossDefeated;
	}

	void HideGauge()
	{
		isGaugeVisible = false;
	}
	bool IsGaugeVisible() const
	{
		return isGaugeVisible;
	}

	HpInfo GetHpInfo() const
	{
		return hpInfo;
	}
};