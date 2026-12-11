#pragma once
#include <Game/Game.h>

/// @brief ミニマップオブジェクトのデータ
struct MiniMapData
{
	MiniMapData(
	    const GameObject _objPlayer,
	    const GameObject _objOtherPlayerController) :
	    objPlayer{ _objPlayer },
	    objOtherPlayerController{ _objOtherPlayerController }
	{
	}

	Resource<Texture> texture{ "Image/UI/mini_map.png" };
	// Resource<Texture> texture{ "Image/MapHeight.png" };

	Component<UITransform> transform{ Vec2{ 1572, 0 }, Vec2{ 348, 348 }, UILayerOrder{}.WithUser(0) };
	Component<UIImage> image{ texture };

	std::vector<GameObject> objIcons{};  ///< アイコンオブジェクトたち
	Vec2 centerPosition{ 1746, 174 };    ///< 中心座標
	size_t index{};

	const size_t OTHER_PLAYERS_MAX{ 4 };

	GameObject objPlayer{};                 ///< プレイヤーのオブジェクト
	GameObject objOtherPlayerController{};  ///< 他プレイヤーのオブジェクト

	GameObject objEnemyController{};       ///< ホスト側の敵管理オブジェクト
	GameObject objOtherEnemyController{};  ///< ゲスト側の敵管理オブジェクト

	bool isEnemyRegistrationCompleted{ false };
};

/// @brief ミニマップオブジェクト
struct MiniMap : ObjectBase<MiniMapData>
{
	using ObjectBase<MiniMapData>::ObjectBase;

	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;

	void SetPosition(UITransform& _transform, const float _angle, const float _radius);

	void SetOtherEnemyController(
	    const GameObject _obj)
	{
		objOtherEnemyController = _obj;
	}
	void SetEnemyController(
	    const GameObject _obj)
	{
		objEnemyController = _obj;
	}

	void SetEnemyRegistrationCompleted(
	    bool completed)
	{
		Data().isEnemyRegistrationCompleted = completed;
	}
};
