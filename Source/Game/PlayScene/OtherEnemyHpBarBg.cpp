#include "pch\pch.h"
#include "OtherEnemyHpBarBg.h"
#include "OtherEnemyHpBar.h"

void OtherEnemyHpBarBg::Start() {}

void OtherEnemyHpBarBg::Update()
{

	OutputDebugStringA("OtherEnemyHpBarBg Update\n");

	auto& hpBar = Get<OtherEnemyHpBar>(ownerOtherEnemyHp);

	if (!hpBar.IsActive())
	{
		OutputDebugStringA("OtherEnemyHpBar Inactive\n");
		DestroyMe();
		GetScene().Destroy(ownerOtherEnemyHp);
		return;
	}
}

void OtherEnemyHpBarBg::SetTargetPosition(
    const Vec3& _position)
{
	transform.position = _position + m_offset;
}
