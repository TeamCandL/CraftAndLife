#include "pch\pch.h"
#include "VirtualKeyboardCursor.h"
#include <Game/Common/Canvas.h>

void VirtualKeyboardCursor::SetSelect(
    const Vec2 _position,
    const Vec2 _size)
{
	transform.position = _position;
	transform.scale    = _size;
}

void VirtualKeyboardCursor::Draw()
{
	Get<Canvas>().DrawBox(transform, Color::FromWebCode(0xFE8504));
}
