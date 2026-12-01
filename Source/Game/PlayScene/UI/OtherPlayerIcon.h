#pragma once
#include <Game/Game.h>

struct OtherPlayerIconData
{
	Resource<Texture> texture{ "Image/UI/OtherPlayerIcon.png" };

	Component<UITransform> transform{ Vec2{ 1688, 199 }, Vec2{ 16, 16 } };

	Component<UIImage> image{ texture };

	// ミニマップの中心座標
	Vec2 miniMapCenterPosition{ 1746, 174 };

	bool isActivePlayer{ false };
};

struct OtherPlayerIcon : ObjectBase<OtherPlayerIconData>
{
	using ObjectBase<OtherPlayerIconData>::ObjectBase;

	void Start() override;
	void Update() override;

	// ミニマップ上の位置を設定
	void SetPosition(const float _angle, const float _radius);

	void SetActivePlayer(
	    const bool _isActivePlayer)
	{
		isActivePlayer = _isActivePlayer;
		if (!isActivePlayer)
		{
			transform.position = Vec2{ 0.0f, 10000.0f };
		}
	}
};