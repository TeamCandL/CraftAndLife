#pragma once
#include "IMiniMapIcon.h"

/// @brief ミニマップ方位アイコンの種類
using MiniMapDirection = int32_t;
/// @brief ミニマップ方位アイコンの種類
enum MiniMapDirection_ : MiniMapDirection
{
	MiniMapDirection_East,   ///< 方角：
	MiniMapDirection_South,  ///< 方角：
	MiniMapDirection_West,   ///< 方角：
	MiniMapDirection_North,  ///< 方角：
	MiniMapDirection_Max,    ///< 方角の最大数
};

/// @brief ミニマップアイコン(方角)のデータ
struct MiniMapIconDirData
{
	MiniMapIconDirData(
	    const MiniMapDirection _direction) :
	    image{ textures[_direction] }
	{
	}

	std::array<Resource<Texture>, 4> textures  ///< テクスチャ
	    {
		    "Image/UI/mini_map_east.png",
		    "Image/UI/mini_map_south.png",
		    "Image/UI/mini_map_west.png",
		    "Image/UI/mini_map_north.png",
	    };

	Component<UITransform> transform{ Vec2{}, Vec2{ 38, 38 }, UILayerOrder{}.WithUser(1) };  ///< UI座標系
	Component<UIImage> image{};                                                              ///< 画像
};

/// @brief ミニマップアイコン(方角)
struct MiniMapIconDir : ObjectBase<MiniMapIconDirData>, IMiniMapIcon
{
	using ObjectBase<MiniMapIconDirData>::ObjectBase;
};
