#pragma once
#include "IMiniMapIcon.h"

/// @brief ミニマップアイコン: 他プレイヤー のデータ
struct MiniMapIconOtherPlayerData
{
	Resource<Texture> texture{ "Image/UI/OtherPlayerIcon.png" };  ///< テクスチャ

	Component<UITransform> transform{ Vec2{ 1688, 199 }, Vec2{ 16, 16 }, UILayerOrder{}.WithUser(1) };  ///< UI座標系
	Component<UIImage> image{ texture };                                                                ///< 画像
};

/// @brief ミニマップアイコン: 他プレイヤー
struct MiniMapIconOtherPlayer : ObjectBase<MiniMapIconOtherPlayerData>, IMiniMapIcon
{
	using ObjectBase<MiniMapIconOtherPlayerData>::ObjectBase;
};
