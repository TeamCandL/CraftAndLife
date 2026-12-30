#pragma once
#include <Base/Base.h>
struct UIImageRectClip : ComponentBase<UIImageRectClip>
{
	UIImageRectClip() {}
	explicit UIImageRectClip(
	    const Resource<ResourceType::Texture>& _texture) :
	    texture{ _texture }
	{
	}
	~UIImageRectClip() = default;

	Resource<ResourceType::Texture> texture{};   ///< テクスチャ
	Color baseColor{ Color::WHITE };             ///< ベースの色
	Color addColor{ Color::CLEAR };              ///< 加法混色
	float left{ 0.0f };                          ///< 左上のx座標
	float top{ 0.0f };                           ///< 左上のy座標
	float right{ 9999.0f };                      ///< 右下のx座標
	float bottom{ 9999.0f };                     ///< 右下のy座標
	Float4 rotateRad{ 0.0f, 0.0f, 0.0f, 0.0f };  ///<
};