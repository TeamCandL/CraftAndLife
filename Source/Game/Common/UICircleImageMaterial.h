#pragma once
#include <Base/Base.h>

struct UICircleImageMaterialProperty_
{
	Float4 ratio{};
	Float4 uvOffset{};
};

using UICircleImageMaterialProperty = MaterialProperty<UICircleImageMaterialProperty_>;