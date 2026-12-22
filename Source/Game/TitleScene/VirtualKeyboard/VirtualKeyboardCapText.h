#pragma once
#include <Game/Game.h>

struct VirtualKeyboardCapTextData
{
	VirtualKeyboardCapTextData(
	    const Vec2 _position,
	    const Vec2 _size,
	    const std::string& _text) :
	    transform{ _position, _size }
	{
		text.content = _text;
	}

	Resource<Font> font{ FontLoadConfig{}
		                     .WithFile("Font/Stick/Stick-Regular.ttf")
		                     .WithFamilyName(L"Stick")
		                     .WithFontSize(64)
		                     .WithFontAlignment(FontAlignment_Center) };
	Resource<Texture> texture{};  ///< テクスチャ

	Component<UITransform> transform{};            ///< 座標系
	Component<UIText> text{ font, Color::WHITE };  ///< 文字
};

struct VirtualKeyboardCapText : ObjectBase<VirtualKeyboardCapTextData>
{
	using ObjectBase<VirtualKeyboardCapTextData>::ObjectBase;
};
