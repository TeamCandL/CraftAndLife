
#pragma once

#include <Game/Game.h>
#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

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

	// 東西南北のマーク
	std::vector<GameObject> points{};

	// 味方プレイヤーのアイコン
	std::array<GameObject, 3> objOtherPlayerIcons{};

	// プレイヤー名と味方アイコン番号を紐付けて管理
	std::unordered_map<std::string, int> playerNameToIconSlot{};

	// 敵の固有IDとアイコンを紐付けて管理
	std::unordered_map<int32_t, GameObject> enemyIcons{};

	// 敵の固有IDとボス判定を紐付けて管理
	std::unordered_map<int32_t, bool> enemyIconIsBoss{};

	// ホスト側の敵管理オブジェクト
	GameObject objEnemyController{};
};

struct MiniMap : ObjectBase<MiniMapData>
{
	using ObjectBase<MiniMapData>::ObjectBase;

	void Start() override;
	void Update() override;
	void SetEnemyController(GameObject obj);
	void SetOtherEnemyController(GameObject obj);
};
