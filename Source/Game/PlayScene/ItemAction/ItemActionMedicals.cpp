#include "pch\pch.h"
#include "ItemActionMedicals.h"
#include "../PlayerHand.h"
#include "../Player.h"
#include "../MainCamera.h"
#include <Game/System/RaycastSystem.h>
#include "../OtherPlayer.h"
#include "../UI/CarouselHotBar.h"
#include "../OtherPlayerController.h"
#include <Base/Manager/AudioManager.h>
#include <Game/Common/EffectObject.h>
#include "../UI/ReticleCircle.h"
#include <Game/PlayScene/PlayScene.h>
#include "../PlaySceneUIController.h"

void ItemActionMedicals::Start()
{
	objHealingEffect = GetScene().Instantiate<EffectObject>("Effect/Resurrecting.efkefc");
}
void ItemActionMedicals::Action(
    const ItemId _itemId,
    PlayerData& _playerData,
    PlayerHandData& _playerHandData)
{
	CarouselHotBar& hotBar = Get<CarouselHotBar>(_playerData.objSlideHotBar);
	if (!hotBar.CanRemoveItem(_itemId))
	{
		return;
	}

	Vec3 positionFrom = _playerData.transform.position + Vec3::Up() * 1.0f;
	Vec3 positionTo   = Get<MainCamera>(_playerData.objMainCamera).GetFocusPosition();

	std::vector<RaycastHitInfo> hitsInfo =
	    Get<RaycastSystem>().RaycastAll(positionFrom, (positionTo - positionFrom).Normalize(), ACTION_RANGE);

	bool isHealing{ false };
	for (auto& hitInfo : hitsInfo)
	{
		if (hitInfo.pObject)
		{
			GameObject objHit = hitInfo.pObject->ToGameObject();
			Tag* pTag         = TryGet<Tag>(objHit);
			if (pTag && pTag->Has("OtherPlayer"))
			{
				isHealing = true;
				if (objHit == objHealTargetOtherPlayer && Get<OtherPlayer>(objHit).Data().hp <= 0)
				{
					healTimeLeftSec -= Get<DeltaTime>();
					if (healTimeLeftSec <= 0.0f)
					{
						healTimeLeftSec = HEAL_TIME;
						hotBar.RemoveItem(_itemId);
						Get<OtherPlayer>(objHit).Data().hp = RESPAWN_HEALTH;
						Get<OtherPlayerController>(_playerData.objOtherPlayerController)
						    .AddRespawn(Get<OtherPlayer>(objHit).Data().name.content, RESPAWN_HEALTH);

						// ヒーラー側にも蘇生SEを再生
						Get<AudioManager>().Play(reviveSE);

						Get<EffectObject>(objHealingEffect).Stop();
						// 蘇生エフェクトを再生
						GetScene().Instantiate<OnceEffectObject>(
						    "Effect/Resurrection.efkefc",
						    Get<Transform>(objHealTargetOtherPlayer).position);
					}
				}
				else
				{
					if (Get<OtherPlayer>(objHit).Data().hp <= 0)
					{
						if (objHealTargetOtherPlayer != objHit)
						{
							objHealTargetOtherPlayer = objHit;
							healTimeLeftSec          = HEAL_TIME;

							// 蘇生対象を見つけたときだけSEを1回再生
							if (!isResuscitationSEPlayed)
							{
								Get<AudioManager>().PlayResuscitation(resuscitationSE);
								isResuscitationSEPlayed = true;

								PlaySceneUIController& uiContrller =
								    Get<PlaySceneUIController>(GetScene<PlayScene>().objPlaySceneUIController);

								Get<ReticleCircle>(uiContrller.Data().objReticleCircle).SetTime(HEAL_TIME);
							}

							// エフェクト再生
							// 治療エフェクトの再生開始
							EffectObject& effect = Get<EffectObject>(objHealingEffect);
							effect.Play();
							Vec3 pos = Get<Transform>(objHealTargetOtherPlayer).position;
							// エフェクトの座標を治療中のプレイヤーの座標にする
							effect.Data().transform.position = Get<Transform>(objHealTargetOtherPlayer).position;
						}
					}
				}
			}
		}
	}

	if (!isHealing)
	{
		healTimeLeftSec = HEAL_TIME;
	}
}

void ItemActionMedicals::Update(
    const ItemId _itemId,
    PlayerData& _playerData,
    PlayerHandData& _playerHandData)
{
	// 入力取得
	AbstructInputSystem& inputSystem = Get<AbstructInputSystem>();
	auto pPlayerInput                = inputSystem.GetPlayerInput();

	if (pPlayerInput->IsAction())
	{
		if (!_playerHandData.isActing)
		{
			_playerHandData.isActing                         = true;
			_playerHandData.transformAnimator.playingTimeSec = 0.0f;
			_playerHandData.transformAnimator.playAnimation  = "usingMedicals";
		}

		_playerHandData.transformAnimator.playToLoop = true;  // 長押し中ならループ追加を要請
	}
	else
	{
		// ボタンを離したときだけフェードアウト
		if (isResuscitationSEPlayed)
		{
			Get<AudioManager>().FadeOutResuscitation();
			isResuscitationSEPlayed = false;
		}

		if (_playerHandData.isActing)
		{
			_playerHandData.isActing = false;

			// 蘇生対象をリセット
			objHealTargetOtherPlayer = {};
			healTimeLeftSec          = HEAL_TIME;

			_playerHandData.transformAnimator.playToLoop = false;

			Get<EffectObject>(objHealingEffect).Stop();
			PlaySceneUIController& uiContrller =
			    Get<PlaySceneUIController>(GetScene<PlayScene>().objPlaySceneUIController);

			Get<ReticleCircle>(uiContrller.Data().objReticleCircle).SetTime(0.0f);
		}
	}

	if (_playerHandData.isActing)
	{
		Action(_itemId, _playerData, _playerHandData);
		if (_playerHandData.transformAnimator.isFinished)
		{
			_playerHandData.isActing = false;
		}
	}
	else
	{
		if (_playerHandData.transformAnimator.isFinished)
		{
			_playerHandData.transformAnimator.playAnimation  = "idleMedicals";
			_playerHandData.transformAnimator.playingTimeSec = 0.0f;
			_playerHandData.isActing                         = false;
		}
	}
}
