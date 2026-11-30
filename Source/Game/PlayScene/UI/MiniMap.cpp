#include "pch\pch.h"
#include "MiniMap.h"
#include "MiniMapPoint.h"
#include "PlayerIcon2.h"
#include "PlayerIcon3.h"
#include "PlayerIcon4.h"

#include "../OtherPlayer.h"
#include "../OtherPlayerController.h"

#include "../EnemyController.h"
#include "../Enemy.h"
#include "../OtherEnemyController.h"
#include "../OtherEnemy.h"

#include <unordered_set>

void MiniMap::Start()
{
	Vec2 centerPosition{ 1746, 174 };

	points.push_back(
	    GetScene().Instantiate<MiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_east.png", centerPosition));

	points.push_back(
	    GetScene().Instantiate<MiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_south.png", centerPosition));

	points.push_back(
	    GetScene().Instantiate<MiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_west.png", centerPosition));

	points.push_back(
	    GetScene().Instantiate<MiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_north.png", centerPosition));

	for (float angle = 0; angle < DirectX::XM_2PI; angle += DirectX::XM_PIDIV2)
	{
		Get<MiniMapPoint>(points[static_cast<int>(angle / DirectX::XM_PIDIV2)]).SetPosition(angle, 150);
	}

	// 仲間プレイヤー用アイコン
	objPlayerIcon2 = GetScene().Instantiate<PlayerIcon2>();
	objPlayerIcon3 = GetScene().Instantiate<PlayerIcon3>();
	objPlayerIcon4 = GetScene().Instantiate<PlayerIcon4>();

	// 初期状態では味方アイコンを非表示にする
	Get<PlayerIcon2>(objPlayerIcon2).SetPosition(0.0f, 10000.0f);
	Get<PlayerIcon3>(objPlayerIcon3).SetPosition(0.0f, 10000.0f);
	Get<PlayerIcon4>(objPlayerIcon4).SetPosition(0.0f, 10000.0f);
}

void MiniMap::Update()
{
	// ----------------------------------------
	// 自分のプレイヤーの情報を取得
	// ----------------------------------------

	if (objPlayer.IsEmpty())
		return;

	Transform& playerTransform = Get<Transform>(objPlayer);

	Vec3 playerPosition = playerTransform.position;
	Vec3 angles         = playerTransform.rotation.ToEuler();

	float playerAngle = angles.y;

	// ----------------------------------------
	// 東西南北のマークを配置
	// ----------------------------------------

	for (float angle = 0; angle < DirectX::XM_2PI; angle += DirectX::XM_PIDIV2)
	{
		Get<MiniMapPoint>(points[static_cast<int>(angle / DirectX::XM_PIDIV2)]).SetPosition(angle - playerAngle, 150);
	}

	// ----------------------------------------
	// 仲間プレイヤーのアイコン更新
	// ----------------------------------------

	if (!objOtherPlayerController.IsEmpty())
	{
		auto& controller   = Get<OtherPlayerController>(objOtherPlayerController);
		auto& otherPlayers = controller.Data().nameToObjOtherPlayer;

		// アイコンを非表示にする処理
		auto HideIcon = [&](int slot)
		{
			switch (slot)
			{
			case 0:
				Get<PlayerIcon2>(objPlayerIcon2).SetPosition(0.0f, 10000.0f);
				break;

			case 1:
				Get<PlayerIcon3>(objPlayerIcon3).SetPosition(0.0f, 10000.0f);
				break;

			case 2:
				Get<PlayerIcon4>(objPlayerIcon4).SetPosition(0.0f, 10000.0f);
				break;
			}
		};

		// 退出したプレイヤーのアイコン管理を解除
		std::erase_if(
		    playerNameToIconSlot,
		    [&](const auto& entry)
		    {
			    if (otherPlayers.find(entry.first) == otherPlayers.end())
			    {
				    HideIcon(entry.second);
				    return true;
			    }

			    return false;
		    });

		// 使用中のアイコン番号を確認
		bool usedSlots[3]{};

		for (const auto& [name, slot] : playerNameToIconSlot)
		{
			if (slot >= 0 && slot < 3)
			{
				usedSlots[slot] = true;
			}
		}

		// 新しいプレイヤーに空いているアイコンを割り当てる
		for (const auto& [name, playerSet] : otherPlayers)
		{
			if (playerNameToIconSlot.find(name) != playerNameToIconSlot.end())
			{
				continue;
			}

			for (int slot = 0; slot < 3; ++slot)
			{
				if (!usedSlots[slot])
				{
					playerNameToIconSlot[name] = slot;
					usedSlots[slot]            = true;
					break;
				}
			}
		}

		// プレイヤーごとにアイコンを更新
		for (const auto& [name, playerSet] : otherPlayers)
		{
			auto slotIt = playerNameToIconSlot.find(name);

			if (slotIt == playerNameToIconSlot.end())
			{
				continue;
			}

			// 一時的に取得できない場合は前の表示位置を維持
			if (!playerSet.objBody)
			{
				continue;
			}

			Vec3 otherPosition = Get<OtherPlayer>(playerSet.objBody).GetPosition();

			float deltaX = otherPosition.x - playerPosition.x;
			float deltaZ = otherPosition.z - playerPosition.z;

			float distance = std::sqrt(deltaX * deltaX + deltaZ * deltaZ);

			float iconAngle = std::atan2(-deltaZ, deltaX) - playerAngle;

			constexpr float viewDistance = 50.0f;
			constexpr float maxRadius    = 130.0f;
			constexpr float mapScale     = maxRadius / viewDistance;

			float radius = std::min(distance * mapScale, maxRadius);
			radius       = std::max(radius, 20.0f);

			switch (slotIt->second)
			{
			case 0:
				Get<PlayerIcon2>(objPlayerIcon2).SetPosition(iconAngle, radius);
				break;

			case 1:
				Get<PlayerIcon3>(objPlayerIcon3).SetPosition(iconAngle, radius);
				break;

			case 2:
				Get<PlayerIcon4>(objPlayerIcon4).SetPosition(iconAngle, radius);
				break;
			}
		}
	}

	// ----------------------------------------
	// 敵アイコンの共通更新処理
	// ----------------------------------------

	auto UpdateEnemyIcon = [&](int32_t enemyId, const Vec3& enemyPosition, bool isBoss, bool alive)
	{
		auto iconIt = enemyIcons.find(enemyId);

		// 死亡した敵は非表示
		if (!alive)
		{
			if (iconIt != enemyIcons.end() && !iconIt->second.IsEmpty())
			{
				Get<MiniMapPoint>(iconIt->second).SetPosition(0.0f, 10000.0f);
			}

			return;
		}

		// ボスと通常敵でアイコンの種類が変わった場合
		if (iconIt != enemyIcons.end())
		{
			auto bossIt = enemyIconIsBoss.find(enemyId);

			if (bossIt != enemyIconIsBoss.end() && bossIt->second != isBoss)
			{
				if (!iconIt->second.IsEmpty())
				{
					GetScene().Destroy(iconIt->second);
				}

				enemyIcons.erase(iconIt);
				enemyIconIsBoss.erase(enemyId);

				iconIt = enemyIcons.end();
			}
		}

		// アイコンが未生成なら生成
		if (iconIt == enemyIcons.end() || iconIt->second.IsEmpty())
		{
			std::string imagePath = isBoss ? "Image/UI/BossIcon.png" : "Image/UI/EnemyIcon.png";

			Vec2 iconSize = isBoss ? Vec2{ 55, 49 } : Vec2{ 16, 16 };

			GameObject icon = GetScene().Instantiate<MiniMapPoint>(iconSize, imagePath, Vec2{ 1746, 174 });

			enemyIcons[enemyId]      = icon;
			enemyIconIsBoss[enemyId] = isBoss;

			iconIt = enemyIcons.find(enemyId);
		}

		// プレイヤーからの距離と方向
		float deltaX = enemyPosition.x - playerPosition.x;
		float deltaZ = enemyPosition.z - playerPosition.z;

		float distance = std::sqrt(deltaX * deltaX + deltaZ * deltaZ);

		float iconAngle = std::atan2(-deltaZ, deltaX) - playerAngle;

		// ミニマップ表示範囲
		constexpr float viewDistance = 50.0f;
		constexpr float maxRadius    = 130.0f;
		constexpr float mapScale     = maxRadius / viewDistance;

		float radius = std::min(distance * mapScale, maxRadius);
		radius       = std::max(radius, 20.0f);

		// アイコン配置
		Get<MiniMapPoint>(iconIt->second).SetPosition(iconAngle, radius);
	};

	// ----------------------------------------
	// 今フレーム確認できた敵ID
	// ----------------------------------------

	std::unordered_set<int32_t> seenEnemyIds;

	// ----------------------------------------
	// ホスト側：EnemyControllerから敵を取得
	// ----------------------------------------

	if (!Data().objEnemyController.IsEmpty())
	{
		auto& enemyController = Get<EnemyController>(Data().objEnemyController);

		auto& allEnemies = enemyController.Data().allAliveEnemies;

		VCU_LOG("ミニマップ：取得した生存敵数 = {}", allEnemies.size());

		for (GameObject objEnemy : allEnemies)
		{
			if (!objEnemy)
				continue;

			Enemy& enemy = Get<Enemy>(objEnemy);

			int32_t enemyId = enemy.GetID();

			seenEnemyIds.insert(enemyId);

			UpdateEnemyIcon(enemyId, enemy.GetPosition(), enemy.Data().isBoss, enemy.Data().alive);
		}
	}

	// ----------------------------------------
	// ゲスト側：OtherEnemyControllerから敵を取得
	// ----------------------------------------

	else if (!Data().objOtherEnemyController.IsEmpty())
	{
		auto& otherEnemyController = Get<OtherEnemyController>(Data().objOtherEnemyController);

		auto& otherEnemies = otherEnemyController.Data().idToObjOtherEnemy;

		for (auto& [enemyId, objOtherEnemy] : otherEnemies)
		{
			if (!objOtherEnemy)
				continue;

			OtherEnemy& enemy = Get<OtherEnemy>(objOtherEnemy);

			int32_t id = static_cast<int32_t>(enemyId);

			seenEnemyIds.insert(id);

			// ボス判定
			bool isBoss = otherEnemyController.IsBossEnemy(enemyId);

			Transform* enemyTransform = TryGet<Transform>(objOtherEnemy);
			// 敵位置
			Vec3 enemyPosition = enemyTransform ? enemyTransform->position : Vec3{ 0, 0, 0 };

			// アイコン更新
			UpdateEnemyIcon(id, enemyPosition, isBoss, !enemy.Data().isDead);
		}
	}

	// ----------------------------------------
	// 今フレーム確認できなかった敵を非表示
	// ----------------------------------------

	for (auto& [enemyId, icon] : enemyIcons)
	{
		if (seenEnemyIds.find(enemyId) == seenEnemyIds.end())
		{
			if (!icon.IsEmpty())
			{
				Get<MiniMapPoint>(icon).SetPosition(0.0f, 10000.0f);
			}
		}
	}
}

// ----------------------------------------
// EnemyController受け取り
// ----------------------------------------

void MiniMap::SetEnemyController(
    GameObject obj)
{
	Data().objEnemyController = obj;
}

// ----------------------------------------
// OtherEnemyController受け取り
// ----------------------------------------

void MiniMap::SetOtherEnemyController(
    GameObject obj)
{
	Data().objOtherEnemyController = obj;
}
