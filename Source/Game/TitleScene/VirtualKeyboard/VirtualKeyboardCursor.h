#pragma once
#include <Game/Game.h>

/// @brief 仮想キーボード選択カーソル
struct VirtualKeyboardCursorData
{
	VirtualKeyboardCursorData(
	    const GameObject _objCanvas) :
	    objCanvas{ _objCanvas }
	{
	}

	GameObject objCanvas{};
	Component<UITransform> transform{};  ///< UI座標系
};

/// @brief 仮想キーボード選択カーソル
struct VirtualKeyboardCursor : ObjectBase<VirtualKeyboardCursorData>
{
	using ObjectBase<VirtualKeyboardCursorData>::ObjectBase;

	/// @brief 選択をセットする
	/// @param _position 起点
	/// @param _size サイズ
	void SetSelect(const Vec2 _position, const Vec2 _size);

	/// @brief 描画処理
	void Draw() override;
};
