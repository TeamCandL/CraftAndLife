#pragma once
#include <Base/Base.h>
#include "SceneType.h"

/// @brief ゲームシーン問わず共通する処理を行うマネージャのデータ
struct GameManagerData
{
};

/// @brief ゲームシーン問わず共通する処理を行うマネージャ
struct GameManager : ObjectBase<GameManagerData>
{
	/// @brief 背景カメラの水平旋回角度
	static float backgroundCameraAngle;

	/// @brief タイトル・ロビー背景の現在時刻
	static float backgroundTimeSec;

	/// @brief 最初に１度だけ呼ばれる処理
	void Start();

	/// @brief 毎フレームの更新処理
	void Update();
};