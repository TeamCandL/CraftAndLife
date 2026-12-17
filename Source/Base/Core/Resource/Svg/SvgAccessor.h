#pragma once
#include <Base/Base.h>

class SvgAccessor
{
  public:
	SvgAccessor(Resource<ResourceType::Svg>& _svg, ComPtr<ID2D1SvgElement> _pElement);
	~SvgAccessor() = default;

  private:
	ComPtr<ID2D1SvgElement> pElement{};
	Resource<ResourceType::Svg> svg_{};
};
