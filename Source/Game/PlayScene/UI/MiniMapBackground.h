#pragma once

#include <Game/Game.h>

struct MiniMapBackgroundData
{
	explicit MiniMapBackgroundData(
	    const GameObject _objPlayer) :
	    objPlayer{ _objPlayer }
	{
	}

	Resource<Texture> mapTexture{ "Image/MapHeight.png" };

	Component<UITransform> transform{ Vec2{ 1546.0f, -26.0f }, Vec2{ 400.0f, 400.0f }, UILayerOrder{}.WithUser(1) };

	Component<UIImageCircle> image{ mapTexture };

	Vec2 centerPosition{ 1746.0f, 174.0f };

	float viewDistance{ 50.0f };
	float displayRadius{ 100.0f };
	float mapWorldSize{ 200.0f };

	GameObject objPlayer{};
};

struct MiniMapBackground : ObjectBase<MiniMapBackgroundData>
{
	using ObjectBase<MiniMapBackgroundData>::ObjectBase;

	void Start() override;
	void Update() override;
};