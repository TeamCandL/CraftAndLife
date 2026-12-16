#pragma once
#include <Game/Game.h>

/// @brief レティクルのデータ
struct ReticleCircleData
{
	Resource<Texture> texture{ "Image/UI/ui_reticle_outer_ring.png" };  ///< テクスチャ

	Component<UITransform> transform{ Vec2{ 895, 475 }, Vec2{ 130, 130 } };  ///< UI座標系
	Component<UIImageCircle> image{};                                        ///< UIサークル画像

	float maxRadius{ 65.0f };
	float minRadius{ 65.0f - 17.0f };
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
