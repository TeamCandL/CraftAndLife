#pragma once
#include <Base/Base.h>

struct UIImageRectClipMaterialProperty_
{
	Float4 RenderableRect{};
	Float4 Rotation{};
};

using UIImageRectClipMaterialProperty = MaterialProperty<UIImageRectClipMaterialProperty_>;
