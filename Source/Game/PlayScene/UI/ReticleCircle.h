#pragma once
#include <Game/Game.h>

/// @brief レティクルのデータ
struct ReticleCircleData
{
	Resource<Texture> texture{ "Image/UI/reticle.png" };  ///< テクスチャ

	Component<UITransform> transform{};  ///< UI座標系
	Component<UIImageCircle> image{};    ///< UIサークル画像

	float maxRadius{ 65.0f };
	float minRadius{ 48.464f };
	float timeMaxSec{};      ///< 時間の最大数
	float timeCurrentSec{};  ///< 現在の時間
};

/// @brief レティクル
struct ReticleCircle : ObjectBase<ReticleCircleData>
{
	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;

	/// @brief 円のゲージに表示する時間を設定する
	/// @param _time 残り時間
	void SetTime(const float _time);
};
