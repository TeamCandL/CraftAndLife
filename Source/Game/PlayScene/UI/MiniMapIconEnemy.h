#pragma once
#include "IMiniMapIcon.h"

/// @brief ミニマップに表示する敵アイコンの種類
using MiniMapIconEnemyType = int32_t;
/// @brief ミニマップに表示する敵アイコンの種類
enum MiniMapIconEnemyType_
{
	MiniMapEnemyType_Normal,  ///< 普通の敵
	MiniMapEnemyType_Boss,    ///< ボス敵
};

/// @brief ミニマップアイコン: 敵 のデータ
struct MiniMapIconEnemyData
{
	MiniMapIconEnemyData(
	    const MiniMapIconEnemyType _type) :
	    image{ textures[_type] }
	{
		transform.scale = (_type == MiniMapEnemyType_Normal) ? Vec2{ 16, 16 } : Vec2{ 55, 49 };
	}

	std::array<Resource<Texture>, 2> textures{
		"Image/UI/EnemyIcon.png",
		"Image/UI/BossIcon.png",
	};  ///< テクスチャ

	Component<UITransform> transform{ Vec2{ 1688, 199 }, Vec2{ 16, 16 }, UILayerOrder{}.WithUser(1) };  ///< UI座標系
	Component<UIImage> image{};                                                                         ///< 画像
};

/// @brief ミニマップアイコン: 敵
struct MiniMapIconEnemy : ObjectBase<MiniMapIconEnemyData>, IMiniMapIcon
{
	using ObjectBase<MiniMapIconEnemyData>::ObjectBase;

	void ChangeEnemyType(
	    const MiniMapIconEnemyType _type)
	{
		image.texture   = textures[_type];
		transform.scale = (_type == MiniMapEnemyType_Normal) ? Vec2{ 16, 16 } : Vec2{ 55, 49 };
	}
};
