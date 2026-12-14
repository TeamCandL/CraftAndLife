#include "pch\pch.h"
#include "Gauge1.h"

#include "../Player.h"
#include "../OtherPlayer.h"
#include "../OtherPlayerController.h"

#include <Game/Manager/SessionManager.h>
#include <Game/PlayScene/Player/PlayerJobType.h>

void Gauge1::Start()
{
	transform.scale.x = maxWidth;
}

void Gauge1::Update()
{
	SessionManager& sessionManager = Get<SessionManager>();

	// FighterのプレイヤーIDを取得
	int32_t playerId = -1;

	for (const int32_t id : sessionManager.RefStatus().memberId)
	{
		int32_t roleId = -1;

		if (sessionManager.TryGetPlayerRole(id, roleId) && roleId == PlayerJobType_Fighter)
		{
			playerId = id;
			break;
		}
	}

	if (playerId == -1)
	{
		transform.scale.x = 0.0f;
		return;
	}

	std::string playerName;

	if (!sessionManager.TryGetPlayerName(playerId, playerName))
	{
		transform.scale.x = 0.0f;
		return;
	}

	int32_t hp    = 0;
	int32_t maxHP = 0;

	if (playerName == sessionManager.RefStatus().name)
	{
		Player& player = Get<Player>(objPlayer);

		hp    = player.Data().hp;
		maxHP = player.Data().maxHP;
	}
	else
	{
		OtherPlayerController& controller = Get<OtherPlayerController>(objOtherPlayerController);

		GameObject objOtherPlayer{};

		if (!controller.TryGetOtherPlayer(playerName, objOtherPlayer))
		{
			transform.scale.x = 0.0f;
			return;
		}

		OtherPlayer& otherPlayer = Get<OtherPlayer>(objOtherPlayer);

		hp    = otherPlayer.GetHP();
		maxHP = otherPlayer.GetMaxHP();
	}

	if (maxHP <= 0)
	{
		transform.scale.x = 0.0f;
		return;
	}

	float hpRate = static_cast<float>(hp) / static_cast<float>(maxHP);

	if (hpRate < 0.0f)
		hpRate = 0.0f;

	if (hpRate > 1.0f)
		hpRate = 1.0f;

	// HPゲージを滑らかに変化させる
	float speed = 5.0f;
	float t     = speed * Get<DeltaTime>();

	if (t > 1.0f)
		t = 1.0f;

	rateOfHp += (hpRate - rateOfHp) * t;

	if (abs(hpRate - rateOfHp) < 0.001f)
		rateOfHp = hpRate;

	transform.scale.x = maxWidth * rateOfHp;
}
