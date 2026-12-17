#pragma once
#include <Game/Game.h>

struct VirtualKeyboardCapData
{
	Resource<Texture> texture{};  ///< テクスチャ

	Component<UITransform> transform{};  ///< 座標系
	Component<UIImageVector> image{};
};

struct VirtualKeyboardCap : ObjectBase<VirtualKeyboardCapData>
{
	void Start() override;
};
