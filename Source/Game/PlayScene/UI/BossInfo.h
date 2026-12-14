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
	Resource<Texture> texture{ "Image/UI/Boss_info.png" };  ///< ボスHPバー背景のテクスチャ

	Resource<ResourceType::Audio> bossBGM{ "BGM_SE/Boss.mp3" };  ///< ボス戦闘時のBGM

	Resource<ResourceType::Audio> bossDefeatBGM{ "BGM_SE/Defeat The Boss.mp3" };  ///< ボス撃破時のBGM

	Component<UITransform> transform{ Vec2{ 657, 0 }, Vec2{ 577, 100 } };  ///< ボスHPバーのUITransformコンポーネント
	Component<UIImage> image{ texture };                                   ///< ボスHPバーのUIImageコンポーネント

	GameObject objBoss{};          ///< ボスのゲームオブジェクト
	int32_t bossEnemyId{ -1 };     ///< ボスの敵ID
	HpInfo hpInfo{};               ///< ボスのHP情報
	bool isBossActive{ false };    ///< ボスがアクティブかどうか
	bool isGaugeVisible{ false };  ///< ボスゲージを表示するかどうか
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

	/// @brief ボスゲージを非表示にする
	void HideGauge()
	{
		isGaugeVisible = false;
	}

	/// @brief ボスゲージが表示中かどうか
	bool IsGaugeVisible() const
	{
		return isGaugeVisible;
	}

	/// @brief オーナーのHP情報を取得する
	/// @return
	HpInfo GetHpInfo() const
	{
		return hpInfo;
	}
};
