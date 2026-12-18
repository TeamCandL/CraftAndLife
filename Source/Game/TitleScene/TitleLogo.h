#pragma once
#include <Game/Game.h>

/// @brief タイトルロゴのデータ
struct TitleLogoData
{
	Resource<Font> font;

	Component<UITransform> transform;
	Component<UIText> text;

	TitleLogoData(
	    Vec2 position,
	    Vec2 scale,
	    Color color,
	    int fontSize           = 128,
	    const char* textString = "Craft&Life") :
	    font(FontLoadConfig{}
	             .WithFile("Font/Stick/Stick-Regular.ttf")
	             .WithFamilyName(L"Stick")
	             .WithFontSize(fontSize)
	             .WithFontAlignment(FontAlignment_Center)),
	    transform(position, scale),
	    text(font, color, textString)
	{
	}
};

/// @brief タイトルロゴ
struct TitleLogo : ObjectBase<TitleLogoData>
{
	using ObjectBase<TitleLogoData>::ObjectBase;

	void Start() override;
};
