#include "MiniMap.h"
#include "MiniMapIconDir.h"
#include "MiniMapIconEnemy.h"
#include "MiniMapIconOtherPlayer.h"
#include "IMiniMapIcon.h"
#include "../OtherPlayerController.h"
#include "../OtherPlayer.h"
#include "../EnemyController.h"
#include "../OtherEnemyController.h"
#include "../Enemy.h"
#include "../OtherEnemy.h"
#include <Game/Manager/SessionManager.h>
#include <Game/Manager/SessionManager/SessionStateReader.h>
#include "MiniMapBackground.h"
#include "MiniMapBacksand.h"

void MiniMap::Start()
{
	for (MiniMapDirection direction{}; direction < MiniMapDirection_Max; direction++)
	{
		objIcons.push_back(GetScene().Instantiate<MiniMapIconDir>(direction));
	}

	for (size_t i = 0; i < OTHER_PLAYERS_MAX; i++)
	{
		objIcons.push_back(GetScene().Instantiate<MiniMapIconOtherPlayer>());
	}
	// ミニマップ背景を生成
	GetScene().Instantiate<MiniMapBackground>(objPlayer);
	GetScene().Instantiate<MiniMapBacksand>(objPlayer);
}

void MiniMap::Update()
{
	if (objPlayer.IsEmpty())
	{
		return;
	}

	Transform& playerTransform = Get<Transform>(objPlayer);

	Vec3 playerPosition = playerTransform.position;
	Vec2 playerAngles   = playerTransform.rotation.ToEuler();

	index = 0;
	static const auto SAFE_REF_ENEMY_ICON =
	    [this](const size_t _index, const MiniMapIconEnemyType _enemyType) -> GameObject&
	{
		while (objIcons.size() <= _index)
		{
			objIcons.push_back(GetScene().Instantiate<MiniMapIconEnemy>(_enemyType));
		}

		Get<MiniMapIconEnemy>(objIcons[_index]).ChangeEnemyType(_enemyType);

		return objIcons[_index];
	};

	static const auto CONVERT_TO_MINIMAP_POS = [&playerPosition,
	                                            &playerAngles](const Vec3 _position) -> std::pair<float, float>
	{
		float deltaX = _position.x - playerPosition.x;
		float deltaZ = _position.z - playerPosition.z;

		float distance = std::sqrt(deltaX * deltaX + deltaZ * deltaZ);

		float iconAngle = std::atan2(-deltaZ, deltaX) - playerAngles.y;

		constexpr float viewDistance = 50.0f;
		constexpr float maxRadius    = 130.0f;
		constexpr float mapScale     = maxRadius / viewDistance;

		float radius = std::min(distance * mapScale, maxRadius);
		radius       = std::max(radius, 20.0f);

		return { iconAngle, radius };
	};

	static const auto REMOVE_DEAD_ICONS = [this]
	{
		const size_t USED_SIZE = index;  // 使われているサイズ
		VCU_LOG("===== REMOVE_DEAD_ICONS =====");
		VCU_LOG("USED_SIZE = {}", USED_SIZE);
		VCU_LOG("objIcons.size() = {}", objIcons.size());

		char buffer[256];

		sprintf_s(
		    buffer,
		    "[MiniMap] REMOVE_DEAD_ICONS: USED_SIZE=%zu, objIcons.size()=%zu\n",
		    USED_SIZE,
		    objIcons.size());

		OutputDebugStringA(buffer);

		for (; index < objIcons.size(); index++)
		{
			sprintf_s(buffer, "[MiniMap] resizeIndex: IconIndex=%zu\n", index);

			OutputDebugStringA(buffer);
			VCU_LOG("削除対象 IconIndex = {}", index);

			GetScene().Destroy(objIcons[index]);
			// SetPosition(Get<UITransform>(), 0.0, 100000);
		}
		objIcons.resize(USED_SIZE);
		VCU_LOG("削除後 objIcons.size() = {}", objIcons.size());

		sprintf_s(buffer, "[MiniMap] AFTER: objIcons.size()=%zu\n", objIcons.size());
		OutputDebugStringA(buffer);
	};

	for (; index < MiniMapDirection_Max; index++)
	{
		SetPosition(Get<UITransform>(objIcons[index]), DirectX::XM_PIDIV2 * index - playerAngles.y, 150);
		UITransform& transform = Get<UITransform>(objIcons[index]);
		char buffer[256];
		sprintf_s(
		    buffer,
		    "[MiniMap] Dir=%zu Pos=(%.2f, %.2f) Scale=(%.2f, %.2f)\n",
		    index,
		    transform.position.x,
		    transform.position.y,
		    transform.scale.x,
		    transform.scale.y);

		OutputDebugStringA(buffer);
	}

	auto& controller   = Get<OtherPlayerController>(objOtherPlayerController);
	auto& otherPlayers = controller.Data().nameToObjOtherPlayer;

	size_t nextIndex = index + OTHER_PLAYERS_MAX;
	for (const auto& [name, playerSet] : otherPlayers)
	{
		Vec3 otherPosition = Get<OtherPlayer>(playerSet.objBody).GetPosition();

		auto [angle, radius] = CONVERT_TO_MINIMAP_POS(otherPosition);
		SetPosition(Get<UITransform>(objIcons[index]), angle, radius);

		index++;
	}
	for (; index < nextIndex; index++)
	{
		SetPosition(Get<UITransform>(objIcons[index]), 0.0, 100000);
	}

	// ----------------------------------------
	// ホスト側：EnemyControllerから敵を取得
	// ----------------------------------------

	if (!objEnemyController.IsEmpty())
	{
		EnemyController& enemyController = Get<EnemyController>(objEnemyController);

		std::vector<GameObject> allEnemies = enemyController.GetAllEnemies();

		VCU_LOG("ミニマップ：取得した生存敵数 = {}", allEnemies.size());

		if (!Data().isEnemyRegistrationCompleted)
		{
			VCU_LOG("ミニマップ：敵の登録が完了していないので、敵のアイコンを生成しない");
			return;
		}

		for (GameObject objEnemy : allEnemies)
		{
			if (!objEnemy)
			{
				continue;
			}

			Enemy& enemy = Get<Enemy>(objEnemy);
			bool isAlive = enemy.GetHp() > 0;

			auto [angle, radius] = CONVERT_TO_MINIMAP_POS(enemy.GetPosition());
			if (!isAlive)
			{
				angle  = 0.0f;
				radius = 10000;
			}

			UITransform* pUITransform = TryGet<UITransform>(SAFE_REF_ENEMY_ICON(index, enemy.IsBoss()));
			if (pUITransform)  // 生成直後はnullptrになるよ
			{
				SetPosition(*pUITransform, angle, radius);
			}
			index++;
		}
	}

	// ----------------------------------------
	// ゲスト側：OtherEnemyControllerから敵を取得
	// ----------------------------------------

	else if (!Data().objOtherEnemyController.IsEmpty())
	{
		if (!Data().isEnemyRegistrationCompleted)
		{
			return;
		}

		OtherEnemyController& otherEnemyController = Get<OtherEnemyController>(Data().objOtherEnemyController);

		// auto& otherEnemies = otherEnemyController.Data().idToObjOtherEnemy;
		auto otherEnemies = otherEnemyController.GetAllOtherEnemies();

		// ID順に並べる
		std::sort(
		    otherEnemies.begin(),
		    otherEnemies.end(),
		    [](const auto& a, const auto& b)
		    {
			    return a.first < b.first;
		    });

		// ID順で敵を処理
		for (const auto& [enemyId, objOtherEnemy] : otherEnemies)
		{
			if (!objOtherEnemy)
			{
				continue;
			}

			OtherEnemy& otherEnemy = Get<OtherEnemy>(objOtherEnemy);

			// ボス判定
			bool isBoss = otherEnemyController.IsBossEnemy(enemyId);

			SessionManager& sessionManager = Get<SessionManager>();
			SessionStateReader reader{ sessionManager };  // TODO: SessionStateReader ってなーに
			const InSessionStatus::EnemyStatus& status =
			    sessionManager.RefStatus().enemiesStatus.at(otherEnemy.Data().enemyId);
			StateTarget target = StateTarget::Enemy(otherEnemy.Data().enemyId);
			int32_t _hp        = 0;
			bool isAlive       = reader.TryGetState(target, "hp", _hp);  // TODO: TryGetStateの戻り値は無視していいんだ…

			isAlive = isAlive && _hp > 0;

			auto [angle, radius] = CONVERT_TO_MINIMAP_POS(otherEnemy.Data().transform.position);
			if (!isAlive)
			{
				angle  = 0.0f;
				radius = 10000;
			}
			UITransform* pUITransform = TryGet<UITransform>(SAFE_REF_ENEMY_ICON(index, isBoss));
			if (pUITransform)
			{
				SetPosition(*pUITransform, angle, radius);
			}
			index++;
		}
	}

	// ほかの使っていないアイコンは消す
	REMOVE_DEAD_ICONS();
}

void MiniMap::SetPosition(
    UITransform& _transform,
    const float _angle,
    const float _radius)
{
	_transform.position = { std::cosf(_angle) * _radius + centerPosition.x - (_transform.scale.x * 0.5f),
		                    std::sinf(_angle) * _radius + centerPosition.y - (_transform.scale.y * 0.5f) };
}
