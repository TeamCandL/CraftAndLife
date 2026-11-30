#pragma once
#include <Game/Game.h>
#include <unordered_map>
#include <map>

struct MiniMapData
{
	MiniMapData(
	    GameObject _objPlayer,
	    GameObject _objOtherPlayerController)
	{
		objPlayer                = _objPlayer;
		objOtherPlayerController = _objOtherPlayerController;
	}

	Resource<Texture> texture{ "Image/UI/mini_map.png" };

	Component<UITransform> transform{ Vec2{ 1572, 0 }, Vec2{ 348, 348 }, UILayerOrder{}.WithUser(0) };

	Component<UIImage> image{ texture };

	GameObject objPlayer{};
	GameObject objOtherPlayerController{};

	GameObject objEnemyController{};
	GameObject objOtherEnemyController{};

	GameObject objPlayerIcon2{};
	GameObject objPlayerIcon3{};
	GameObject objPlayerIcon4{};

	// プレイヤー名と味方アイコン番号を紐付けて管理
	std::map<std::string, int> playerNameToIconSlot{};

	std::vector<GameObject> points{};

	// 敵の固有IDとアイコンを紐付けて管理
	std::unordered_map<int32_t, GameObject> enemyIcons{};

	// 敵の固有IDとボス判定を紐付けて管理
	std::unordered_map<int32_t, bool> enemyIconIsBoss{};
};

struct MiniMap : ObjectBase<MiniMapData>
{
	using ObjectBase<MiniMapData>::ObjectBase;

	void Start() override;
	void Update() override;

	void SetEnemyController(GameObject obj);

	void SetOtherEnemyController(GameObject obj);
};
