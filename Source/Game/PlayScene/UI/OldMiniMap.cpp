#include "pch\pch.h"
#include "OldMiniMap.h"
#include "OldMiniMapPoint.h"
#include "OtherPlayerIcon.h"

#include "../OtherPlayer.h"
#include "../OtherPlayerController.h"

#include "../EnemyController.h"
#include "../Enemy.h"
#include "../OtherEnemyController.h"
#include "../OtherEnemy.h"

#include "../../Manager/SessionManager/SessionStateReader.h"

#include <unordered_set>

void OldMiniMap::Start()
{
	Vec2 centerPosition{ 1746, 174 };

	points.push_back(
	    GetScene().Instantiate<OldMiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_east.png", centerPosition));
	points.push_back(
	    GetScene().Instantiate<OldMiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_south.png", centerPosition));
	points.push_back(
	    GetScene().Instantiate<OldMiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_west.png", centerPosition));
	points.push_back(
	    GetScene().Instantiate<OldMiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_north.png", centerPosition));

	for (float angle = 0; angle < DirectX::XM_2PI; angle += DirectX::XM_PIDIV2)
	{
		Get<OldMiniMapPoint>(points[static_cast<int>(angle / DirectX::XM_PIDIV2)]).SetPosition(angle, 150);
	}

	// 仲間プレイヤー用アイコン
	objOtherPlayerIcons[0] = GetScene().Instantiate<OtherPlayerIcon>();
	objOtherPlayerIcons[1] = GetScene().Instantiate<OtherPlayerIcon>();
	objOtherPlayerIcons[2] = GetScene().Instantiate<OtherPlayerIcon>();

	// 初期状態では味方アイコンを非表示にする
	Get<OtherPlayerIcon>(objOtherPlayerIcons[0]).SetActivePlayer(false);
	Get<OtherPlayerIcon>(objOtherPlayerIcons[1]).SetActivePlayer(false);
	Get<OtherPlayerIcon>(objOtherPlayerIcons[2]).SetActivePlayer(false);
}

void OldMiniMap::Update()
{
	// ----------------------------------------
	// 自分のプレイヤーの情報を取得
	// ----------------------------------------

	if (objPlayer.IsEmpty())
	{
		return;
	}

	Transform& playerTransform = Get<Transform>(objPlayer);

	playerPosition = playerTransform.position;
	angles         = playerTransform.rotation.ToEuler();

	// ----------------------------------------
	// 東西南北のマークを配置
	// ----------------------------------------

	for (float angle = 0; angle < DirectX::XM_2PI; angle += DirectX::XM_PIDIV2)
	{
		Get<OldMiniMapPoint>(points[static_cast<int>(angle / DirectX::XM_PIDIV2)]).SetPosition(angle - angles.y, 150);
	}

	// ----------------------------------------
	// 仲間プレイヤーのアイコン更新
	// ----------------------------------------

	if (!objOtherPlayerController.IsEmpty())
	{
		auto& controller   = Get<OtherPlayerController>(objOtherPlayerController);
		auto& otherPlayers = controller.Data().nameToObjOtherPlayer;

		// 退出したプレイヤーのアイコン管理を解除

		for (const auto& [name, playerSet] : otherPlayers)
		{
			if (playerNameToIconSlot.count(name) == 0)
			{
				playerNameToIconSlot[name];
			}
			Get<OtherPlayerIcon>(objOtherPlayerIcons[playerNameToIconSlot[name]])
			    .SetActivePlayer(otherPlayers.find(name) != otherPlayers.end());
		}

		//	// 使用中のアイコン番号を確認
		//	bool usedSlots[3]{};

		//	for (const auto& [name, slot] : playerNameToIconSlot)
		//	{
		//		if (slot >= 0 && slot < 3)
		//		{
		//			usedSlots[slot] = true;
		//		}
		//	}

		//	// 新しいプレイヤーに空いているアイコンを割り当てる
		//	for (const auto& [name, playerSet] : otherPlayers)
		//	{
		//		if (playerNameToIconSlot.find(name) != playerNameToIconSlot.end())
		//		{
		//			continue;
		//		}

		//		for (int slot = 0; slot < 3; ++slot)
		//		{
		//			if (!usedSlots[slot])
		//			{
		//				playerNameToIconSlot[name] = slot;
		//				usedSlots[slot]            = true;
		//				break;
		//			}
		//		}
		//	}

		//	// プレイヤーごとにアイコンを更新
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

			float iconAngle = std::atan2(-deltaZ, deltaX) - angles.y;

			constexpr float viewDistance = 50.0f;
			constexpr float maxRadius    = 130.0f;
			constexpr float mapScale     = maxRadius / viewDistance;

			float radius = std::min(distance * mapScale, maxRadius);
			radius       = std::max(radius, 20.0f);

			Get<OtherPlayerIcon>(objOtherPlayerIcons[slotIt->second]).SetPosition(iconAngle, radius);
		}
	}

	// ----------------------------------------
	// 今フレーム確認できた敵ID
	// ----------------------------------------

	std::unordered_set<int32_t> seenEnemyIds;

	// ----------------------------------------
	// ホスト側：EnemyControllerから敵を取得
	// ----------------------------------------

	if (!Data().objEnemyController.IsEmpty())
	{
		EnemyController& enemyController = Get<EnemyController>(Data().objEnemyController);

		std::vector<GameObject> allEnemies = enemyController.GetAllEnemies();

		VCU_LOG("ミニマップ：取得した生存敵数 = {}", allEnemies.size());

		for (GameObject objEnemy : allEnemies)
		{
			if (!objEnemy)
				continue;

			Enemy& enemy = Get<Enemy>(objEnemy);
			bool _alive  = enemy.GetHp() > 0;

			int32_t enemyId = enemy.GetID();

			seenEnemyIds.insert(enemyId);
			UpdateEnemyIcon(enemyId, enemy.GetPosition(), enemy.IsBoss(), _alive);
		}
	}

	// ----------------------------------------
	// ゲスト側：OtherEnemyControllerから敵を取得
	// ----------------------------------------

	else if (!Data().objOtherEnemyController.IsEmpty())
	{
		OtherEnemyController& otherEnemyController = Get<OtherEnemyController>(Data().objOtherEnemyController);

		auto& otherEnemies = otherEnemyController.Data().idToObjOtherEnemy;

		for (auto& [enemyId, objOtherEnemy] : otherEnemies)
		{
			if (!objOtherEnemy)
				continue;

			OtherEnemy& otherEnemy = Get<OtherEnemy>(objOtherEnemy);

			int32_t id = static_cast<int32_t>(enemyId);

			seenEnemyIds.insert(id);

			// ボス判定
			bool isBoss = otherEnemyController.IsBossEnemy(enemyId);

			SessionManager& sessionManager = Get<SessionManager>();
			SessionStateReader reader(sessionManager);
			const InSessionStatus::EnemyStatus& status =
			    sessionManager.RefStatus().enemiesStatus.at(otherEnemy.Data().enemyId);
			StateTarget target = StateTarget::Enemy(otherEnemy.Data().enemyId);
			int32_t _hp        = 0;
			reader.TryGetState(target, "hp", _hp);
			bool isAlive = _hp > 0;
			if (_hp <= 0 || isAlive == false)
			{
				VCU_LOG("敵死んだ");
			}
			Vec3 enemyPosition = status.position;

			// アイコン更新
			UpdateEnemyIcon(id, enemyPosition, isBoss, isAlive);
		}
	}

	// ----------------------------------------
	// 今フレーム確認できなかった敵を非表示
	// ----------------------------------------

	// for (auto& [enemyId, icon] : enemyIcons)
	//{
	//	if (seenEnemyIds.find(enemyId) == seenEnemyIds.end())
	//	{
	//		if (!icon.IsEmpty())
	//		{
	//			Get<OldMiniMapPoint>(icon).SetPosition(0.0f, 10000.0f);
	//		}
	//	}
	// }
}

// ----------------------------------------
// EnemyController受け取り
// ----------------------------------------

void OldMiniMap::SetEnemyController(
    GameObject obj)
{
	Data().objEnemyController = obj;
}

// ----------------------------------------
// OtherEnemyController受け取り
// ----------------------------------------

void OldMiniMap::SetOtherEnemyController(
    GameObject obj)
{
	Data().objOtherEnemyController = obj;
}

// ----------------------------------------
// 敵アイコンの共通更新処理
// ----------------------------------------

void OldMiniMap::UpdateEnemyIcon(
    int32_t enemyId,
    const Vec3& enemyPosition,
    bool isBoss,
    bool isAlive)
{
	if (!isAlive)
	{
		VCU_LOG("ミニマップ：敵アイコン削除 enemyId = {}, isBoss = {}", enemyId, isBoss);
		Get<OldMiniMapPoint>(enemyIcons[enemyId]).SetPosition(0.0f, -1000000);
		enemyIcons.erase(enemyId);
		return;
	}

	auto iconIt = enemyIcons.find(enemyId);

	//// ボスと通常敵でアイコンの種類が変わった場合
	// if (iconIt != enemyIcons.end())
	//{
	//	auto bossIt = enemyIconIsBoss.find(enemyId);

	//	if (bossIt != enemyIconIsBoss.end() && bossIt->second != isBoss)
	//	{
	//		if (!iconIt->second.IsEmpty())
	//		{
	//			GetScene().Destroy(iconIt->second);
	//		}

	//		enemyIcons.erase(iconIt);
	//		enemyIconIsBoss.erase(enemyId);

	//		iconIt = enemyIcons.end();
	//	}
	//}

	// アイコンが未生成なら生成
	if (iconIt == enemyIcons.end() || iconIt->second.IsEmpty())
	{
		std::string imagePath = isBoss ? "Image/UI/BossIcon.png" : "Image/UI/EnemyIcon.png";

		Vec2 iconSize = isBoss ? Vec2{ 55, 49 } : Vec2{ 16, 16 };

		enemyIcons[enemyId]      = GetScene().Instantiate<OldMiniMapPoint>(iconSize, imagePath, Vec2{ 1746, 174 });
		enemyIconIsBoss[enemyId] = isBoss;

		iconIt = enemyIcons.find(enemyId);
		VCU_LOG("ミニマップ：敵アイコン生成 enemyId = {}, isBoss = {}", enemyId, isBoss);
	}

	// プレイヤーからの距離と方向
	float deltaX = enemyPosition.x - playerPosition.x;
	float deltaZ = enemyPosition.z - playerPosition.z;

	float distance = std::sqrt(deltaX * deltaX + deltaZ * deltaZ);

	float iconAngle = std::atan2(-deltaZ, deltaX) - angles.y;

	// ミニマップ表示範囲
	constexpr float viewDistance = 50.0f;
	constexpr float maxRadius    = 130.0f;
	constexpr float mapScale     = maxRadius / viewDistance;

	float radius = std::min(distance * mapScale, maxRadius);
	radius       = std::max(radius, 20.0f);

	// アイコン配置
	Get<OldMiniMapPoint>(iconIt->second).SetPosition(iconAngle, radius);
};