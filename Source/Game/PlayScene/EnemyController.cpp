#include "pch\pch.h"
#include "EnemyController.h"
#include "Enemy.h"
#include "UI/BossInfo.h"
#include "UI/BossHp.h"
#include "UI/BossName.h"
#include "UI/BossGauge.h"
#include "UI/BossGaugeR.h"
#include "EnemyHpBar.h"
#include "PlaySceneUIController.h"

void EnemyController::Start() {}

void EnemyController::Update() {}

/// @brief 敵をControllerのリストに追加する
/// @param _enemy
void EnemyController::AddEnemy(
    const GameObject _enemy)
{
	// 敵に固有IDを割り振る
	Enemy& enemy = Get<Enemy>(_enemy);

	enemy.SetID(nextEnemyId++);
	allEnemies.push_back(_enemy);
	allAliveEnemies.push_back(_enemy);

	// ID割り当て後にステートを登録
	NetworkActorServer& networkActor = Get<NetworkActorServer>(Data().objNetworkActorServer);

	networkActor.EnemyStateRegistries(_enemy);
	networkActor.AddRegisteredEnemy();

	if (enemy.Data().isBoss)
	{
		PlaySceneUIController playSceneUIController = Get<PlaySceneUIController>(objPlaySceneUIController);
		Get<BossInfo>(playSceneUIController.Data().objBossInfo).SetBoss(_enemy);
		Get<BossInfo>(playSceneUIController.Data().objBossInfo).SetActive(true);
		Get<BossHp>(playSceneUIController.Data().objBossHp).SetActive(true);
		Get<BossName>(playSceneUIController.Data().objBossName).SetActive(true);
		Get<BossGauge>(playSceneUIController.Data().objBossGauge).SetActive(true);
		Get<BossGaugeR>(playSceneUIController.Data().objBossGaugeR).SetActive(true);
	}
	else
	{
		objEnemyHpBar.push_back(
		    GetScene().Instantiate<EnemyHpBar>(_enemy, enemy.GetPosition(), enemy.Data().hp, enemy.Data().hp));
	}
}

/// @brief 全ての敵の座標を取得する
/// @return
std::vector<Vec3> EnemyController::GetAllEnemyPosition()
{
	std::vector<Vec3> enemyPositions;

	for (const GameObject obj : allEnemies)
	{
		if (obj.IsEmpty())
		{
			continue;
		}

		enemyPositions.push_back(Get<Enemy>(obj).GetPosition());
	}

	return enemyPositions;
}

/// @brief 全ての敵の向きを取得する
/// @return
std::vector<float> EnemyController::GetAllEnemyAngleY()
{
	std::vector<float> enemyAngles;

	for (const GameObject obj : allEnemies)
	{
		if (obj.IsEmpty())
			continue;

		enemyAngles.push_back(Get<Enemy>(obj).GetAngleY());
	}

	return enemyAngles;
}

/// @brief 全ての敵のIDを取得する
/// @return
std::vector<int32_t> EnemyController::GetAllEnemyId()
{
	std::vector<int32_t> enemyIds;

	for (const GameObject obj : allEnemies)
	{
		if (obj.IsEmpty())
			continue;
		enemyIds.push_back(Get<Enemy>(obj).GetID());
	}

	return enemyIds;
}

/// @brief 全ての敵のステータスを全て取得する
/// @return
std::vector<EnemyStatus> EnemyController::GetAllEnemyStatus()
{
	std::vector<EnemyStatus> allStatus;

	for (const GameObject obj : allEnemies)
	{
		if (obj.IsEmpty())
			continue;

		allStatus.push_back(Get<Enemy>(obj).GetStatus());
		EnemyStatus status = Get<Enemy>(obj).GetStatus();

		VCU_LOG("enemycontrollerdata: ID={}", status.enemyId);
	}
	VCU_LOG("送信する敵の数: {}", allStatus.size());

	return allStatus;
}

/// @brief 全ての敵のGameObjectを取得する
/// @return
std::vector<GameObject> EnemyController::GetAllEnemies()
{
	return allEnemies;
}

/// @brief 全ての生きている敵のGameObjectを取得する
/// @return
std::vector<GameObject> EnemyController::GetAllAliveEnemies()
{
	return allAliveEnemies;
}

/// @brief 敵の被ダメージ処理を呼び出す
/// @param enemyId ダメージを受ける敵のID
/// @param damage ダメージ量
void EnemyController::DamagedEnemy(
    int32_t enemyId,
    int32_t damage)
{
	for (const GameObject& enemyObj : allEnemies)
	{
		Enemy& enemy = Get<Enemy>(enemyObj);

		if (enemy.GetID() != enemyId)
		{
			continue;
		}

		enemy.Damaged(damage);
		return;
	}

	VCU_LOG("ダメージ対象の敵が見つかりません: ID={}", enemyId);
}

/// @brief 一覧から指定したIDの敵を削除する
/// @param enemyId
void EnemyController::RemoveEnemy(
    int32_t enemyId)
{
	for (GameObject& enemyObj : allEnemies)
	{
		if (enemyObj.IsEmpty())
		{
			continue;
		}

		Enemy& enemy = Get<Enemy>(enemyObj);

		if (enemy.GetID() != enemyId)
		{
			continue;
		}

		// 管理スロットだけを空にする
		enemyObj = {};

		return;
	}
}

/// @brief 指定したIDの敵が存在するか確認
/// @param enemyId
/// @return
bool EnemyController::IsExistEnemy(
    int32_t enemyId)
{
	for (GameObject& enemyObj : allEnemies)
	{
		if (enemyObj.IsEmpty())
		{
			continue;
		}

		if (Get<Enemy>(enemyObj).GetID() == enemyId)
		{
			return true;
		}
	}

	return false;
}

/// @brief NetworkActorServerのGameObjectを設定する
/// @param obj
void EnemyController::SetNetworkActorServer(
    GameObject obj)
{
	Data().objNetworkActorServer = obj;
}

/// @brief NetworkActorServerのGameObjectを取得する
/// @return
GameObject EnemyController::GetNetworkActorServer() const
{
	return Data().objNetworkActorServer;
}

/// @brief 敵の死亡処理を行う
/// @param _objEnemy
void EnemyController::DeadEnemy(
    GameObject _objEnemy)
{
	int32_t targetId = Get<Enemy>(_objEnemy).GetID();

	PopEnemy(targetId);
}

/// @brief 敵をControllerの生存リストから削除する
/// @param _targetId
void EnemyController::PopEnemy(
    int32_t _targetId)
{
	for (auto it = allAliveEnemies.begin(); it != allAliveEnemies.end();)
	{
		if (it->IsEmpty())
		{
			it = allAliveEnemies.erase(it);
			continue;
		}

		if (Get<Enemy>(*it).GetID() == _targetId)
		{
			allAliveEnemies.erase(it);
			return;
		}

		++it;
	}
}
