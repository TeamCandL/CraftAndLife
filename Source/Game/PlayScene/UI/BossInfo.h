#pragma once
#include <Game/Game.h>

/// @brief ボスのHP情報
struct HpInfo
{
	int32_t maxHP{};   ///< ボスの最大HP
	int32_t hp{};      ///< ボスの現在HP
	float rateOfHp{};  ///< ボスのHPの割合
};

/// @brief ボスHPバーのデータ
struct BossInfoData
{
	Resource<Texture> texture{ "Image/UI/Boss_info.png" };

	// BOSS戦BGM
	Resource<ResourceType::Audio> bossBGM{ "BGM_SE/Boss.mp3" };

	// BOSS撃破BGM
	Resource<ResourceType::Audio> bossDefeatBGM{ "BGM_SE/Defeat The Boss.mp3" };

	Component<UITransform> transform{ Vec2{ 657, 0 }, Vec2{ 577, 100 } };
	Component<UIImage> image{ texture };

	GameObject objBoss{};
	int32_t bossEnemyId{ -1 };
	HpInfo hpInfo{};
	bool isBossActive{ false };
};

/// @brief ボスHPバーの情報
struct BossInfo : ObjectBase<BossInfoData>
{
	// using ObjectBase<BossInfoData>::ObjectBase;
	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;

	/// @brief ホスト用、HPバーを表示するボスのゲームオブジェクトを設定する
	/// @param objBoss_
	void SetBoss(GameObject objBoss_);

	/// @brief ゲスト用、HPバーを表示するボスの情報を設定する
	/// @param enemyId
	/// @param maxHP
	void SetBoss(int32_t enemyId, int32_t maxHP);

	/// @brief
	/// @return
	bool IsBossActive() const
	{
		return isBossActive;
	}

	/// @brief オーナーのHP情報を取得する
	/// @return
	HpInfo GetHpInfo() const
	{
		return hpInfo;
	}
};
