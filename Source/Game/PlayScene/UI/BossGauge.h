#pragma once
#include <Game/Game.h>

/// @brief ホスト用のボスのHPゲージ(本体)のデータ
struct BossGaugeData
{
	/// @brief コンストラクタ	※必ずボスの情報保管オブジェクトを渡すこと
	/// @param _objBossInfo 情報保管オブジェクト
	BossGaugeData(
	    GameObject _objBossInfo) :
	    objBossInfo{ _objBossInfo }
	{
	}

	Resource<Texture> texture{ "Image/UI/BossGauge.png" };  ///< ボスのHPゲージのテクスチャ

	Component<UITransform> transform{ Vec2{ 672, 50 },
		                              Vec2{ 547, 38 } };  ///< ボスのHPゲージのUITransformコンポーネント
	Component<UIImage> image{ texture };                  ///< ボスのHPゲージの画像コンポーネント

	float rateOfHp{};          ///< ボスの現在HPの割合
	GameObject objBossInfo{};  ///< ボスの情報保管オブジェクト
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
