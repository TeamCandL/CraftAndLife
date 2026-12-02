#include "pch\pch.h"
#include "MiniMap.h"
#include "MiniMapPoint.h"

#include "../Player.h"
#include "../MainCamera.h"
#include "../EnemyType.h"

#include <Game/Manager/SessionManager.h>
#include <Game/Manager/SessionManager/SessionStateReader.h>

#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

namespace
{
	constexpr float viewDistance = 50.0f;
	constexpr float maxRadius    = 130.0f;
	constexpr float mapScale     = maxRadius / viewDistance;

	const Vec2 miniMapCenterPosition{ 1746, 174 };

	constexpr float hiddenRadius = 10000.0f;

	// ワールド座標からミニマップ上の位置を計算
	void SetMapPosition(
	    MiniMapPoint& point,
	    const Vec3& targetPosition,
	    const Vec3& playerPosition,
	    const float playerAngle)
	{
		const float deltaX = targetPosition.x - playerPosition.x;
		const float deltaZ = targetPosition.z - playerPosition.z;

		const float distance = std::sqrt(deltaX * deltaX + deltaZ * deltaZ);

		const float iconAngle = std::atan2(-deltaZ, deltaX) - playerAngle;

		float radius = std::min(distance * mapScale, maxRadius);
		radius       = std::max(radius, 20.0f);

		point.SetPosition(iconAngle, radius);
	}
}  // namespace

void MiniMap::Start()
{
	// ----------------------------------------
	// 東西南北のマークを生成
	// ----------------------------------------

	points.push_back(
	    GetScene().Instantiate<MiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_east.png", miniMapCenterPosition));

	points.push_back(
	    GetScene().Instantiate<MiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_south.png", miniMapCenterPosition));

	points.push_back(
	    GetScene().Instantiate<MiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_west.png", miniMapCenterPosition));

	points.push_back(
	    GetScene().Instantiate<MiniMapPoint>(Vec2{ 38, 38 }, "Image/UI/mini_map_north.png", miniMapCenterPosition));

	for (float angle = 0; angle < DirectX::XM_2PI; angle += DirectX::XM_PIDIV2)
	{
		Get<MiniMapPoint>(points[static_cast<int>(angle / DirectX::XM_PIDIV2)]).SetPosition(angle, 150.0f);
	}

	// ----------------------------------------
	// 味方プレイヤー用アイコンを生成
	// ----------------------------------------

	for (int i = 0; i < 3; ++i)
	{
		objOtherPlayerIcons[i] =
		    GetScene().Instantiate<MiniMapPoint>(Vec2{ 16, 16 }, "Image/UI/OtherPlayerIcon.png", miniMapCenterPosition);

		Get<MiniMapPoint>(objOtherPlayerIcons[i]).SetPosition(0.0f, hiddenRadius);
	}
}

void MiniMap::Update()
{
	// ----------------------------------------
	// 自分のプレイヤー情報を取得
	// ----------------------------------------

	if (!objPlayer)
	{
		return;
	}

	Player& player = Get<Player>(objPlayer);

	const Vec3 playerPosition = player.GetPosition();

	// カメラのY角度を取得
	const GameObject objMainCamera = player.Data().objMainCamera;

	if (!objMainCamera)
	{
		return;
	}

	const float playerAngle = Get<MainCamera>(objMainCamera).GetAngleY();

	SessionManager& sessionManager = Get<SessionManager>();

	SessionStateReader reader{ sessionManager };

	// ----------------------------------------
	// 東西南北のマークを更新
	// ----------------------------------------

	for (float angle = 0; angle < DirectX::XM_2PI; angle += DirectX::XM_PIDIV2)
	{
		Get<MiniMapPoint>(points[static_cast<int>(angle / DirectX::XM_PIDIV2)])
		    .SetPosition(angle - playerAngle, 150.0f);
	}

	// ----------------------------------------
	// 味方プレイヤーの情報を取得
	// ----------------------------------------

	std::vector<std::pair<std::string, Vec3>> otherPlayerPositions;

	const std::string& selfName = sessionManager.RefStatus().name;

	sessionManager.ForeachPlayerStatus(
	    [&](const std::string& name, const InSessionStatus::PlayerStatus& status)
	    {
		    if (name == selfName)
		    {
			    return;
		    }

		    otherPlayerPositions.emplace_back(name, status.position);
	    });

	// ----------------------------------------
	// 退出したプレイヤーのアイコン管理を解除
	// ----------------------------------------

	std::unordered_set<std::string> currentPlayerNames;

	for (const auto& [name, position] : otherPlayerPositions)
	{
		currentPlayerNames.insert(name);
	}

	for (auto it = playerNameToIconSlot.begin(); it != playerNameToIconSlot.end();)
	{
		if (currentPlayerNames.find(it->first) == currentPlayerNames.end())
		{
			it = playerNameToIconSlot.erase(it);
		}
		else
		{
			++it;
		}
	}

	// ----------------------------------------
	// 使用中のアイコン番号を確認
	// ----------------------------------------

	bool usedSlots[3]{};

	for (const auto& [name, slot] : playerNameToIconSlot)
	{
		if (slot >= 0 && slot < 3)
		{
			usedSlots[slot] = true;
		}
	}

	// ----------------------------------------
	// 味方プレイヤーのアイコンを更新
	// ----------------------------------------

	for (const auto& [name, position] : otherPlayerPositions)
	{
		auto slotIt = playerNameToIconSlot.find(name);

		// 新しいプレイヤーに空いているアイコンを割り当てる
		if (slotIt == playerNameToIconSlot.end())
		{
			int freeSlot = -1;

			for (int slot = 0; slot < 3; ++slot)
			{
				if (!usedSlots[slot])
				{
					freeSlot = slot;
					break;
				}
			}

			if (freeSlot == -1)
			{
				continue;
			}

			playerNameToIconSlot[name] = freeSlot;
			usedSlots[freeSlot]        = true;

			slotIt = playerNameToIconSlot.find(name);
		}

		const int slot = slotIt->second;

		if (slot < 0 || slot >= 3)
		{
			continue;
		}

		SetMapPosition(Get<MiniMapPoint>(objOtherPlayerIcons[slot]), position, playerPosition, playerAngle);
	}

	// ----------------------------------------
	// 使用していない味方アイコンを非表示
	// ----------------------------------------

	for (int slot = 0; slot < 3; ++slot)
	{
		if (!usedSlots[slot])
		{
			Get<MiniMapPoint>(objOtherPlayerIcons[slot]).SetPosition(0.0f, hiddenRadius);
		}
	}

	// ----------------------------------------
	// 敵アイコンの共通更新処理
	// ----------------------------------------

	std::unordered_set<int32_t> deadEnemyIds;

	sessionManager.ForeachEnemyStatus(
	    [&](int enemyId, const InSessionStatus::EnemyStatus& enemyStatus)
	    {
		    const int32_t id = static_cast<int32_t>(enemyId);

		    // 敵の生存状態を取得
		    bool alive = false;

		    // ステートがまだ登録されていない敵は処理しない
		    if (!reader.TryGetState(StateTarget::Enemy(id), "alive", alive))
		    {
			    return;
		    }

		    // 死亡している敵は削除対象にする
		    if (!alive)
		    {
			    Get<IssueManager>().Error(L"敵消えたよ！");
			    deadEnemyIds.insert(id);
			    return;
		    }

		    // Dragonだけをボスとして扱う
		    const bool isBoss = enemyStatus.enemyType == static_cast<int32_t>(EnemyType::Dragon);

		    auto iconIt = enemyIcons.find(id);

		    // ボスと通常敵でアイコンの種類が変わった場合
		    if (iconIt != enemyIcons.end())
		    {
			    auto bossIt = enemyIconIsBoss.find(id);

			    if (bossIt != enemyIconIsBoss.end() && bossIt->second != isBoss)
			    {
				    if (iconIt->second)
				    {
					    GetScene().Destroy(iconIt->second);
				    }

				    enemyIcons.erase(iconIt);
				    enemyIconIsBoss.erase(id);

				    iconIt = enemyIcons.end();
			    }
		    }

		    // アイコンが未生成、または削除済みなら生成
		    if (iconIt == enemyIcons.end() || !iconIt->second)
		    {
			    const std::string imagePath = isBoss ? "Image/UI/BossIcon.png" : "Image/UI/EnemyIcon.png";

			    const Vec2 iconSize = isBoss ? Vec2{ 55, 49 } : Vec2{ 16, 16 };

			    GameObject icon = GetScene().Instantiate<MiniMapPoint>(iconSize, imagePath, miniMapCenterPosition);

			    enemyIcons[id]      = icon;
			    enemyIconIsBoss[id] = isBoss;

			    iconIt = enemyIcons.find(id);
		    }

		    // 敵アイコンの位置を更新
		    SetMapPosition(Get<MiniMapPoint>(iconIt->second), enemyStatus.position, playerPosition, playerAngle);
	    });

	// ----------------------------------------
	// 死亡した敵のアイコンを削除
	// ----------------------------------------

	for (const int32_t id : deadEnemyIds)
	{
		auto it = enemyIcons.find(id);

		if (it != enemyIcons.end())
		{
			if (it->second)
			{
				GetScene().Destroy(it->second);
			}

			enemyIcons.erase(it);
		}

		enemyIconIsBoss.erase(id);
	}
}

void MiniMap::SetEnemyController(
    GameObject obj)
{
	Data().objEnemyController = obj;
}

void MiniMap::SetOtherEnemyController(
    GameObject obj)
{
	// SessionManagerから敵情報を取得するため使用しない
}