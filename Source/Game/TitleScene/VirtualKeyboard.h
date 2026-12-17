#pragma once
#include <Game/Game.h>

struct VirtualKeyboardData
{
	Resource<Svg> qwerty{};
};

struct VirtualKeyboard : ObjectBase<VirtualKeyboardData>
{
	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;

	/// @brief SVGからキーボードを読み込む
	/// @param _svg SVG
	void Load(const Resource<Svg>& _svg);
};
