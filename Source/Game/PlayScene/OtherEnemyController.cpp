#include "OtherEnemyController.h"
#include "OtherEnemy.h"
#include <Game/Manager/SessionManager.h>
#include "UI/BossInfo.h"
#include "UI/BossHp.h"
#include "UI/BossName.h"
#include "UI/BossGauge.h"
#include "UI/BossGaugeR.h"
#include "OtherEnemyHpBar.h"
#include "Enemy.h"
#include "PlaySceneUIController.h"
#include "UI/MiniMap.h"

#include "../Manager/SessionManager/SessionStateReader.h"

void OtherEnemyController::Start() {}

void OtherEnemyController::Update()
{
	// VCU_LOG("OtherEnemyController Update!");
	SessionManager& sessionManager = Get<SessionManager>();

	// セッション情報から消えた敵のオブジェクトを破棄
	for (auto& [enemyId, obj] : idToObjOtherEnemy)
	{
		if (!sessionManager.IsExistEnemy(enemyId))
		{
			GetScene().Destroy(obj);
		}
	}

	for (auto& [enemyId, obj] : idToObjOtherEnemyHpBar)
	{
		if (!sessionManager.IsExistEnemy(enemyId))
		{
			GetScene().Destroy(obj);
		}
	}

	int enemyStateSize = sessionManager.GetEnemyStateSize();

	if (enemySpawnList.size() < enemyStateSize)
	{
		PlaySceneUIController& uiController = Get<PlaySceneUIController>(Data().objPlaySceneUIController);

		Get<MiniMap>(uiController.Data().objMiniMap).SetEnemyRegistrationCompleted(false);
	}

	while (enemySpawnList.size() < enemyStateSize)
	{
		int listSize = enemySpawnList.size();
		enemySpawnList.push_back({ listSize });
		VCU_LOG("呼ばれたぜよ");
		allEnemyCount++;
	}

	// セッション内の敵情報をもとにほかプレイヤー側の敵を管理
	std::erase_if(
	    idToObjOtherEnemy,
	    [](const auto& pair)
	    {
		    return !pair.second;
	    });

	sessionManager.ForeachEnemyStatus(
	    [this](int enemyId, const InSessionStatus::EnemyStatus& status)
	    {
		    VCU_LOG("受信ステータス: ID={}, enemyType={}", enemyId, status.enemyType);
		    // 敵オブジェクトが未生成なら生成
		    if (idToObjOtherEnemy.count(enemyId) ==
		        0)  // idToObjOtherEnemyに登録されてなければ敵の生成処理をし、idToObjOtherEnemyに登録をする
		    {

			    EnemyType type = ToEnemyType(status.enemyType);

			    VCU_LOG("OtherEnemy生成開始: ID={}", enemyId);
			    VCU_LOG("OtherEnemyTypeIns: Type={}", static_cast<int>(type));

			    if (!enemySpawnList[enemyId].IsSpawned())
			    {
				    GameObject obj = GetScene().Instantiate<OtherEnemy>(enemyId, type);
				    enemySpawnList[enemyId].Spawned();

				    idToObjOtherEnemy[enemyId] = obj;  // 敵IDと紐づけて敵の情報をidToObjOtherEnemyに登録
				    VCU_LOG("OtherEnemyID:", enemyId);
				    VCU_LOG("OtherEnemyTypeIns: Type={}", static_cast<int>(type));
			    }
		    }
		    else
		    {
			    if (idToObjOtherEnemyHpBar.count(enemyId) !=
			        0)  // 取得した敵IDのHPバーが生成済み(idToObjOtherEnemyHpBarに登録済)ならreturnする
			    {
				    return;
			    }

			    EnemyType type = ToEnemyType(status.enemyType);

			    SessionManager& sessionManager = Get<SessionManager>();
			    SessionStateReader reader(sessionManager);

			    StateTarget target = StateTarget::Enemy(enemyId);
			    int32_t _hp        = 0;
			    if (!reader.TryGetState(target, "hp", _hp))
			    {
				    VCU_LOG("OtherEnemyのHP取得失敗: ID={}", enemyId);
				    return;
			    }

			    // ステータスを経由して敵HPを取得しHPバーを生成
			    InSessionStatus::EnemyStatus enemyStatus = sessionManager.RefEnemyStatus(enemyId);
			    Vec3 _position                           = enemyStatus.position;
			    GameObject obj                           = idToObjOtherEnemy.at(enemyId);
			    GameObject hpBar = GetScene().Instantiate<OtherEnemyHpBar>(obj, _position, _hp, _hp);
			    objOtherEnemyHpBar.push_back(hpBar);

			    // ボスなら、ここでBossInfoに対象の敵IDを設定する
			    if (IsBossEnemy(enemyId))
			    {
				    VCU_LOG("ボスOtherEnemy生成: ID={}", enemyId);

				    int32_t maxHP = EnemyParam::Hp[static_cast<int>(type)];

				    PlaySceneUIController& uiController = Get<PlaySceneUIController>(Data().objPlaySceneUIController);

				    Get<BossInfo>(uiController.Data().objBossInfo).SetBoss(enemyId, maxHP);

				    Get<BossHp>(uiController.Data().objBossHp).SetActive(true);
				    Get<BossName>(uiController.Data().objBossName).SetActive(true);
				    Get<BossGauge>(uiController.Data().objBossGauge).SetActive(true);
				    Get<BossGaugeR>(uiController.Data().objBossGaugeR).SetActive(true);
			    }
			    idToObjOtherEnemyHpBar[enemyId] = hpBar;  // 生成したHPバーを敵IDと紐づけて登録
		    }
	    });

	// 敵の登録完了判定
	if (enemyStateSize > 0 && allEnemyCount == enemyStateSize && idToObjOtherEnemyHpBar.size() == enemyStateSize)
	{
		VCU_LOG("===== 敵登録完了 =====");
		VCU_LOG("EnemyStateSize={}", enemyStateSize);
		VCU_LOG("OtherEnemyCount={}", idToObjOtherEnemy.size());

		for (auto& [enemyId, obj] : idToObjOtherEnemy)
		{
			VCU_LOG("EnemyID={}", enemyId);
		}
		PlaySceneUIController& uiController = Get<PlaySceneUIController>(Data().objPlaySceneUIController);

		Get<MiniMap>(uiController.Data().objMiniMap).SetEnemyRegistrationCompleted(true);
	}
}

bool OtherEnemyController::IsBossEnemy(
    const int _id)
{
	VCU_LOG("お呼ばれ！");
	SessionManager& sessionManager = Get<SessionManager>();
	SessionStateReader reader(sessionManager);

	StateTarget target = StateTarget::Enemy(_id);
	bool _isBoss       = 0;
	if (!reader.TryGetState(target, "isBoss", _isBoss))
	{
		VCU_LOG("OtherEnemyのHP取得失敗: ID={}", _id);
		return false;
	}
	VCU_LOG("OtherEnemyIDinIsboss: isBoss={}", _isBoss);
	return _isBoss;
}

std::vector<std::pair<int, GameObject>> OtherEnemyController::GetAllOtherEnemies()
{
	std::vector<std::pair<int, GameObject>> enemies;
	for (const auto& [enemyId, obj] : Data().idToObjOtherEnemy)
	{
		// 空のオブジェクトは無視する
		if (!obj)
		{
			continue;
		}
		enemies.emplace_back(enemyId, obj);
	}
	return enemies;
}
