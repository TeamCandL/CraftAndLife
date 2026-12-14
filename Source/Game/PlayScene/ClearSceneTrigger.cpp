#include "ClearSceneTrigger.h"
#include <Game/ClearScene/ClearScene.h>
#include "DayController.h"
#include "ClearFade.h"
#include "PlaySceneUIController.h"
#include "UI/BossInfo.h"

#include <Game/Manager/SessionManager.h>
#include "Player/HelthState.h"

namespace
{
	/// @brief 参加中の全プレイヤーが死亡しているか
	bool AreAllPlayersDead(
	    SessionManager& _sessionManager)
	{
		const InSessionStatus& STATUS = _sessionManager.RefStatus();

		// 参加者がいなければ判定しない
		if (STATUS.memberNames.empty())
		{
			return false;
		}

		// 自分自身のステートを取得
		const StateRegistry* SELF_REGISTRY = _sessionManager.GetSelfStateRegistry();

		// 自分のステートが登録されていなければ判定しない
		if (SELF_REGISTRY == nullptr)
		{
			return false;
		}

		// 自分自身のステート一覧
		const std::vector<StateChange> SELF_STATES = SELF_REGISTRY->GetAllStates();

		// 参加者全員の死亡状態を確認
		for (const std::string& playerName : STATUS.memberNames)
		{
			// 自分自身の場合
			if (playerName == STATUS.name)
			{
				auto it = std::ranges::find(SELF_STATES, std::string{ "helthState" }, &StateChange::name);

				// 自分の死亡状態が取得できなければ判定しない
				if (it == SELF_STATES.end())
				{
					return false;
				}

				const int32_t* healthState = std::get_if<int32_t>(&it->value);

				if (healthState == nullptr || *healthState != HelthState_Dead)
				{
					return false;
				}
			}
			// 他プレイヤーの場合
			else
			{
				auto playerIt = STATUS.playersStatus.find(playerName);

				// プレイヤー情報がまだ届いていない
				if (playerIt == STATUS.playersStatus.end())
				{
					return false;
				}

				const auto& STATES = playerIt->second.states;

				auto stateIt = STATES.find("helthState");

				// 死亡状態がまだ届いていない
				if (stateIt == STATES.end())
				{
					return false;
				}

				const int32_t* healthState = std::get_if<int32_t>(&stateIt->second);

				// int32_t以外、または生存中なら全員死亡ではない
				if (healthState == nullptr || *healthState != HelthState_Dead)
				{
					return false;
				}
			}
		}

		// 全員の死亡を確認できた
		return true;
	}
}  // namespace

void ClearSceneTrigger::Update()
{
	// フェードオブジェクトを取得
	ClearFade& fade = Get<ClearFade>(Data().objClearFade);

	// フェード中なら何もしない
	if (fade.Data().isFading)
	{
		return;
	}

	// Backspaceの長押し判定
	if (Get<InputSystem>().GetKey(KeyCode::Back))
	{
		Data().backspaceHoldTime += Get<DeltaTime>();

		if (Data().backspaceHoldTime >= ClearSceneTriggerData::HOLD_TIME)
		{
			fade.StartFade(ResultType::GameOver);
			return;
		}
	}
	else
	{
		Data().backspaceHoldTime = 0.0f;
	}

	// 全プレイヤーが死亡したらゲームオーバー
	SessionManager& sessionManager = Get<SessionManager>();

	if (AreAllPlayersDead(sessionManager))
	{
		fade.StartFade(ResultType::GameOver);
		return;
	}

	// Enterの長押し判定
	if (Get<InputSystem>().GetKey(KeyCode::Enter))
	{
		Data().enterHoldTime += Get<DeltaTime>();

		if (Data().enterHoldTime >= ClearSceneTriggerData::HOLD_TIME)
		{
			// 強制CLEARにしてBGM終了を待たずに遷移
			fade.StartFade(ResultType::Clear, true);
			return;
		}
	}
	else
	{
		Data().enterHoldTime = 0.0f;
	}

	// 現在の日数と時刻を取得
	DayController& dayController = Get<DayController>(Data().objDayController);

	const int32_t CURRENT_DAY = dayController.GetCurrentDay();
	const float CURRENT_TIME  = dayController.GetCurrentTimeSec();

	// 3日目の昼45秒を経過したらボスの撃破状態を確認
	if (CURRENT_DAY >= 3 && CURRENT_TIME >= 45.0f && CURRENT_TIME < 90.0f)
	{
		// UIコントローラーからBossInfoを取得
		PlaySceneUIController& uiController = Get<PlaySceneUIController>(Data().objPlaySceneUIController);

		BossInfo& bossInfo = Get<BossInfo>(uiController.GetBossInfoObject());

		// ボス撃破済みならクリア
		if (bossInfo.IsBossDefeated())
		{
			fade.StartFade(ResultType::Clear);
		}
		// ボス未撃破ならゲームオーバー
		else
		{
			fade.StartFade(ResultType::GameOver);
		}
	}
}