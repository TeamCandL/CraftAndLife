#pragma once
#include <Game/Game.h>

struct VirtualKeyboardData
{
};

struct VirtualKeyboard : ObjectBase<VirtualKeyboardData>
{
	void Start() override;
	void Update() override;
};
