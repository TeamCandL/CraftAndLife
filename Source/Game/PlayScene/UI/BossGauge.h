#pragma once
#include <Game/Game.h>

/// @brief ホスト用のボスのHPゲージ(本体)のデータ
struct BossGaugeData
{
	BossGaugeData(
	    GameObject _objBossInfo) :
	    objBossInfo{ _objBossInfo }
	{
	}

	Resource<Texture> texture{ "Image/UI/BossGauge.png" };

	Component<UITransform> transform{ Vec2{ 672, 50 }, Vec2{ 547, 38 } };
	Component<UIImage> image{ texture };

	float rateOfHp{};          ///< ボスのHPの割合
	GameObject objBossInfo{};  ///< ボスのHP数値
};

/// @brief ホスト用のボスのHPゲージ本体（変動する方）
struct BossGauge : ObjectBase<BossGaugeData>
{
	using ObjectBase<BossGaugeData>::ObjectBase;
	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;
};
