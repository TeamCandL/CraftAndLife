#pragma once
#include <Game/Game.h>

/// @brief タイトル・ロビー背景カメラ
struct TitleCameraData
{
	float angle{};
};

/// @brief タイトル・ロビー背景カメラ
struct TitleCamera : cha::ObjectBase<TitleCameraData>
{
	using cha::ObjectBase<TitleCameraData>::ObjectBase;

	void Start() override;
	void Update() override;
};