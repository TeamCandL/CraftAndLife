#pragma once
#include <Game/Game.h>

/// @brief バーチャルキーボード、キーセレクターのデータ
struct VirtualKeyboardSelectorData
{
	Resource<Texture> top{};
	Resource<Texture> bottom{};
	Resource<Texture> left{};
	Resource<Texture> right{};
};

/// @brief バーチャルキーボード、キーセレクター
struct VirtualKeyboardSelector : ObjectBase<VirtualKeyboardSelectorData>
{
	/// @brief 指定のキーキャップを覆うように座標を設定する
	/// @param _begin
	/// @param _size
	void SetPosition(const Vec2 _begin, const Vec2 _size);
};
