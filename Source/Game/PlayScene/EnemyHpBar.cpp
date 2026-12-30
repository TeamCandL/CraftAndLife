#include "pch\pch.h"
#include "EnemyHpBar.h"
#include "Enemy.h"
#include <Game/System/CameraSystem.h>
#include <Base/Manager/ScreenSize.h>
#include <algorithm>
#include "EnemyHpBarBackGround.h"

void EnemyHpBar::Start()
{
	Enemy& enemy = Get<Enemy>(ownerEnemy);
	hp = maxHp = enemy.GetHp();

	targetHpRatio = hpRatio;

	objBackGround = GetScene().Instantiate<EnemyHpBarBg>(ToGameObject(), m_worldPosition);

	// 初期化処理
}

void EnemyHpBar::Update()
{
	// 敵から最新のHPと座標を同期
	if (!ownerEnemy.IsEmpty())
	{
		Enemy& enemy = Get<Enemy>(ownerEnemy);
		SetTargetPosition(enemy.GetPosition());
		SetHp(enemy.Data().hp);

		// HPゲージを滑らかに変化させる
		float speed = 5.0f;
		float t     = speed * Get<DeltaTime>();

		if (t > 1.0f)
			t = 1.0f;

		hpRatio += (targetHpRatio - hpRatio) * t;

		if (abs(targetHpRatio - hpRatio) < 0.001f)
			hpRatio = targetHpRatio;

		barTransform.scale.x = BAR_WIDTH * hpRatio;
	}

	if (hp <= 0)
	{
		SetActive(false);
		DestroyMe();
	}
}

void EnemyHpBar::OnDestroy()
{
	if (!objBackGround.IsEmpty())
	{
		Get<EnemyHpBarBg>(objBackGround).SetActive(false);
		Get<EnemyHpBarBg>(objBackGround).DestroyMe();
	}
}

void EnemyHpBar::SetTargetPosition(
    const Vec3& position)
{
	transform.position = position;
	transform.position.y += m_offset.y;
	Get<EnemyHpBarBg>(objBackGround).SetTargetPosition(position);
}

void EnemyHpBar::SetHp(
    const int32_t _hp)
{
	hp = _hp;

	if (maxHp > 0)
	{
		targetHpRatio = static_cast<float>(hp) / static_cast<float>(maxHp);
	}
	else
	{
		targetHpRatio = 1.0f;
	}

	targetHpRatio = std::clamp(targetHpRatio, 0.0f, 1.0f);
}
