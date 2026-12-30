#pragma once
#include <Base/Base.h>

/// @brief 便利系
namespace Utility
{

}

/// @brief トポロジカルソート関連の便利系
namespace Utility::Topological
{
	/// @brief トポロジカルソートでソートする
	/// @param _input
	/// @param _result
	void Sort(const std::vector<std::vector<size_t>>& _input, std::vector<size_t>& _result);
}  // namespace Utility::Topological
