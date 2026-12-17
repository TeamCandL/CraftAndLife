#pragma once
#include <Base/Base.h>

/// @brief UI ベクター画像の描画コンポーネント
struct UIImageVector : ComponentBase<UIImageVector>
{
	UIImageVector() {}

	explicit UIImageVector(
	    const Resource<ResourceType::Svg>& _svg) :
	    svg{ _svg }
	{
	}
	~UIImageVector() = default;

	Resource<ResourceType::Svg> svg{};  ///< テクスチャ
};
