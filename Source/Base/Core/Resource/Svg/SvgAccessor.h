#pragma once
#include <Base/Base.h>

class SvgAccessor
{
  public:
	SvgAccessor(
	    Resource<ResourceType::Svg>& _svg,
	    ComPtr<ID2D1SvgElement> _pElement) :
	    pElement{ _pElement },
	    svg_{ _svg }
	{
	}

	~SvgAccessor() = default;

	std::optional<SvgAccessor> GetParent() {}
	std::optional<SvgAccessor> FindElementById(
	    const std::string_view _fieldName)
	{
		// pElement->
	}

	template <typename T> std::optional<T> FindAttributeValue(const std::string_view _fieldName);
	// void

  private:
	ComPtr<ID2D1SvgElement> pElement{};
	Resource<ResourceType::Svg> svg_{};
};
