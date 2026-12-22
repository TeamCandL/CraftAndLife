#include "Player.h"
#include "PlayerAttackColl.h"
#include "IMainCamera.h"
#include "Player/PlayerControllerNormal.h"
#include "pch\pch.h"
#include <Game/System/AbstructInputSystem.h>
#include "Entity.h"
#include <Game/PlayScene/TerrainSystem.h>
#include <Game/PlayScene/EntitySystem.h>
#include <Game/Manager/SessionManager.h>
#include <Game/PlayScene/PlayerBag.h>
#include <Game/PlayScene/UI/HotBar.h>
#include <string>
#include "PlayerHand.h"
#include "PlayerGetUp.h"
#include "Player/IPlayerJobController.h"
#include "Player/PlayerJobControllerHealer.h"
#include "Player/PlayerJobControllerTank.h"
#include "Player/PlayerJobControllerFighter.h"
#include "Player/PlayerJobControllerArcher.h"
#include "StateRegistry.h"
#include <Base/Manager/AudioManager.h>
#include <Game/Manager/SessionManager/SessionStateReader.h>
#include <Game/PlayScene/DebugPoint.h>
#include <shigaLibrary/SgRandom.h>
#include <Game/PlayScene/ClearFade.h>
#include <Game/Common/EffectObject.h>
#include "Gift/GiftRequestSelector.h"
#include "PlayerGetUp.h"

void Player::Start()
{
#ifdef _DEBUG
	filterAddItemOnJob = false;
#else
	filterAddItemOnJob = true;
#endif  // _DEBUG

	obb.isTrigger = true;

	transform.scale = Vec3::One() * 200.0f;
	obb.offset      = OBB_OFFSET;
	obb.scale       = Vec3::One() * OBB_SCALE;
	obb.isTrigger   = true;

	// プレイヤーコントローラー作成
	objPlayerController = GetScene().Instantiate<PlayerControllerNormal>();
	objPlayerHand       = GetScene().Instantiate<PlayerHand>(this->ToGameObject());
	objPlayerGetUp      = GetScene().Instantiate<PlayerGetUp>(this->ToGameObject());
	Get<PlayerGetUp>(objPlayerGetUp).RegisterAnimation(Data());

	// ジャンプの初期化
	jumpVelocity = 0.0f;
	isJumping    = false;

	// 初期位置の地面の高さを取得
	transform.position.y = Get<TerrainSystem>().GetHeight(transform.position.x, transform.position.z);

	// バッグ作成
	objPlayerBag = GetScene().Instantiate<PlayerBag>();

	// ホットバー作成
	objHotbar = GetScene().Instantiate<HotBar>();

	// ホットバーが選択するアイテムが切り替わった際に呼ばれるコールバックをセット
	Get<HotBar>(objHotbar).SetOnChangedSelectedItemCallback(
	    [this]()
	    {
		    // 選択中のアイテムをプレイヤーの手にセット
		    HotBar& hotbar = Get<HotBar>(objHotbar);
		    Get<PlayerHand>(objPlayerHand).SetItem(hotbar.GetSelectedItemId());
		    VCU_LOG("change selected item");
	    });

	// ジョブ割り振り
	if (!isJobAssigned)
	{
		const auto& status = Get<SessionManager>().RefStatus();

		// 自分のプレイヤーIDを取得
		auto nameIt = std::ranges::find(status.memberNames, status.name);

		if (nameIt != status.memberNames.end())
		{
			const size_t index = std::distance(status.memberNames.begin(), nameIt);

			if (index < status.memberId.size())
			{
				const int32_t playerId = status.memberId[index];

				// 自分のロールIDを取得
				auto roleIt = status.memberRoles.find(playerId);

				if (roleIt != status.memberRoles.end())
				{
					const int32_t roleId = roleIt->second;

					if (roleId >= 0 && roleId < PlayerJobType_Max)
					{
						SetJob(static_cast<PlayerJobType>(roleId));
						isJobAssigned = true;
					}
				}
			}
		}
	}

	// transformAnimator.animations["lying"] = {
	//	TransformAnimationKey{ 0.0f,
	//	                       Vec3{ -88.0f, 0.1f, -91.0f },
	//	                       Quaternion::FromEuler(Vec3{ -1.4f, 0.0f, 0.0f }),
	//	                       Vec3{ 200.0f, 200.0f, 200.0f } },
	// };
}

void Player::Update()
{
	SessionManager& sessionManager = Get<SessionManager>();
	std::string playerName         = sessionManager.RefStatus().name;
#ifdef USE_IMGUI
	ImGui::Begin("Player");
	if (ImGui::Button("ClearItem"))
	{
		ClearAllItem();
	}
	ImGui::DragInt("anim", &animIndex, 1, 0);
	ImGui::DragInt("jobType", &jobType, 1, 0, 3);
	ImGui::DragFloat("animSpeed", &animSpeed, 1.0f, 0.0f);
	ImGui::DragFloat("rotationX", &transform.rotation.x, 1, 0);
	ImGui::DragFloat("rotationY", &transform.rotation.y, 1, 0);
	ImGui::Text("プレイヤー名：%s", playerName.c_str());
	ImGui::Separator();
	ImGui::DragFloat3("offset", transform.position.v, 0.0001f);
	ImGui::Checkbox("無敵", &isInvincible);
#endif

	Vec3 angles = transform.rotation.ToEuler();
#ifdef USE_IMGUI
	ImGui::DragFloat3("angles", angles.v, DirectX::XM_PI / 180.0f);
#endif
	transform.rotation = Quaternion::FromEuler(angles);
#ifdef USE_IMGUI

	if (ImGui::Button("出力"))
	{
		fs::path filePath{ "./animDumpForPlayer.txt" };
		std::ofstream ofs{ filePath, std::ios::app };

		if (ofs)
		{
			ofs << std::format(
			           "TransformAnimationKey{{ 0.0f, Vec3{{ {:f}f, {:f}f, {:f}f }}, Quaternion::FromEuler(Vec3{{ "
			           "{:f}f, {:f}f, "
			           "{:f}f }}), Vec3{{ "
			           "{:f}f, {:f}f, "
			           "{:f}f }} }}",
			           transform.position.x,
			           transform.position.y,
			           transform.position.z,
			           angles.x,
			           angles.y,
			           angles.z,
			           transform.scale.x,
			           transform.scale.y,
			           transform.scale.z)
			    << std::endl;
		}

		ofs.close();
	}

	if (ImGui::Button(isAnimPreviewingDebug ? "アニメーション設定終了" : "アニメーション設定する"))
	{
		isAnimPreviewingDebug = !isAnimPreviewingDebug;

		if (isAnimPreviewingDebug)
		{
			transformAnimator.playAnimation = "";
		}
		else
		{
			transformAnimator.playAnimation = "idle";
		}
	}

	ImGui::End();
#endif
	if (isAnimPreviewingDebug)

	{
		transformAnimator.playAnimation = "";
		return;
	}

	if (Get<InputSystem>().GetKeyDown(KeyCode::J))
	{
		SetJob((jobType + 1) % PlayerJobType_Max);
	}

	nowAttackCoolTime -= Get<DeltaTime>();
	nowDamagedCoolTime -= Get<DeltaTime>();

	// プレイヤーの更新処理
	Get<IPlayerController>(objPlayerController).Update(Data());

	// カメラが操作可能かをセットする
	Get<IMainCamera>(objMainCamera).SetActiveControl(!IsShownGiftRequestSelector());

	// カメラの更新処理
	Get<IMainCamera>(objMainCamera).UpdatePositionFromTarget(this->ToGameObject());

	if (helthState == HelthState_Live)
	{
		// 起き上がり演出が完了しているか確認
		if (!Get<PlayerGetUp>(objPlayerGetUp).IsGetUp())
		{
			static bool isCam = false;
			if (Get<InputSystem>().GetKeyDown(KeyCode::U))
			{
				isCam = true;
				// 起き上がり演出を開始
				// transform.rotation = Quaternion::FromEuler(Vec3{ -1.4f, 0.0f, 0.0f });
				// transformAnimator.playAnimation = "lying";
			}

			if (isCam)
			{
				// カメラ操作を無効化
				Get<IMainCamera>(objMainCamera).SetActiveControl(false);
			}

			// bool flag = false;
			// if (flag)
			//  起き上がり演出中の更新
			currentAnimTime = models[jobType].Get().GetCurrentAnimTime();
			Get<PlayerGetUp>(objPlayerGetUp).Update(Data());

			//// 演出側のTransformをPlayer本体に反映
			// const auto& getUpTransform = Get<PlayerGetUp>(objPlayerGetUp).GetTransform();

			// transform.position = getUpTransform.position;
			// transform.rotation = getUpTransform.rotation;
			// transform.scale    = getUpTransform.scale;
		}
		else
		{
			MoveBody();
		}
	}
	else if (helthState == HelthState_Dead)
	{
		DeadAnim();
		Dead();
	}

	//// お試しで出してるエンティティ 辞めました。
	// if (Get<AbstructInputSystem>().GetPlayerInput()->IsInteractBegin())
	//{
	//	SpawnItem(9);
	// }

	/*if (Get<InputSystem>().GetKeyDown(KeyCode::T))
	{
	    SpawnItem(8);
	}*/

	// 近くのアイテムを拾う
	UpdatePickNearestItem();

	if (isOpenCraftUI == false)
	{
		HotBar& hotbar = Get<HotBar>(objHotbar);
		// 選択スロットのアイテムを投げ捨てる ギフトリクエスト選択がされていない状態なら可能！
		if (Get<AbstructInputSystem>().GetPlayerInput()->IsInteractBegin() && !IsShownGiftRequestSelector())
		{
			if (hotbar.CanRemoveSelectedItem())
			{
				ItemId selectedItemId = hotbar.GetSelectedItemId();
				hotbar.RemoveSelectedItem();
				SpawnItem(selectedItemId);

				// アイテムを捨てたときのSE
				Get<AudioManager>().Play(lostWeaponSE);
			}
		}

		// ホットバーのスロットの動作を更新する
		hotbar.UpdateSlot();
	}

	/*
	//テスト用
	 // HPゲージ動作確認用：1秒ごとに10ダメージ
	 hpTestTimer += Get<DeltaTime>();

	 if (hpTestTimer >= 1.0f)
	 {
	     Damaged(10);
	     hpTestTimer = 0.0f;
	 }
	*/

	if (Get<InputSystem>().GetKeyDown(KeyCode::K))
	{
		Damaged(10, transform.position);
	}
	if (Get<InputSystem>().GetKeyDown(KeyCode::L))
	{
		Respawn(maxHP);
	}
	if (Get<InputSystem>().GetKeyDown(KeyCode::I))
	{
		DeadAnim();
	}

	UpdateGiftRequestSelector();

	if (!objJobController.IsEmpty())
	{
		Get<IPlayerJobController>(objJobController).Update(Data());
	}

	Get<LightManager>().SetPosition(transform.position);
}

void Player::Draw()
{
	Get<Dx11Manager>().SetShader(shaderFront);
	Get<Dx11Manager>().SetMaterial(transform.GetMaterial());

#ifdef _DEBUG
	ImGui::Begin("PlayerDraw");
	float animTime = models[jobType].Get().currentAnimTime;
	ImGui::DragFloat("currentAnimTime", &animTime, 0.0001f);
	models[jobType].Get().SetCurrentAnimTime(animTime);
	ImGui::End();
#endif

	// Get<DeltaTime>() * animSpeed * 0.0001f
	models[jobType].Get().Draw(Get<DeltaTime>() * animSpeed, animIndex);

	// アニメーション開始時間を設定
	PlayerGetUp& getUp = Get<PlayerGetUp>(objPlayerGetUp);

	if (getUp.IsSetAnimTime())
	{
		models[jobType].Get().SetCurrentAnimTime(getUp.GetStartAnimTime());
		getUp.ResetSetAnimTime();
	}

	const auto& subParts{ models[jobType].Get().subParts };

	for (const auto& parts : subParts)
	{
		Get<Dx11Manager>().SetSurface(parts.mesh);
		Get<Dx11Manager>().SetMaterial(parts.material);
		Get<Dx11Manager>().SetMaterial(parts.transformMaterial);
		Get<Dx11Manager>().Draw();
	}
}

void Player::DrawShadowMap()
{
	Get<Dx11Manager>().SetShader(shadowShader);
	Get<Dx11Manager>().SetMaterial(transform.GetMaterial());

	const auto& subParts{ models[jobType].Get().subParts };
	for (const auto& parts : subParts)
	{
		Get<Dx11Manager>().SetSurface(parts.mesh);
		Get<Dx11Manager>().SetMaterial(parts.material);
		Get<Dx11Manager>().SetMaterial(parts.transformMaterial);
		Get<Dx11Manager>().Draw();
	}
}

void Player::AttackCollider()
{
	if (nowAttackCoolTime <= 0.0f)
	{
		// 通常の剣による攻撃
		GetScene().Instantiate<PlayerAttackColl>(transform.position, damage, ATTACK_COLL_LIFE_TIME, false);

		nowAttackCoolTime = ATTACK_COOL_TIME;
	}
}

void Player::Damaged(
    int32_t damage,
    const Vec3 _worldPosition)
{
	// クリアフェード中はダメージを受けない
	if (ClearFade::IsClearFadeStarted())
	{
		return;
	}

	// デバッグ用。無敵状態ならダメージ判定をスキップ
	if (isInvincible)
	{
		return;
	}
	if (nowDamagedCoolTime <= 0.0f && hp > 0)
	{
		nowDamagedCoolTime = DAMAGED_COOL_TIME;

		if (isHoldShield)
		{
			Vec3 dir = _worldPosition - transform.position;

			float dot = DirectX::XMVectorGetX(DirectX::XMVector3Dot(transform.Forward(), dir));

			// 有効角度のcosf
			float thresholdDot = std::cosf(shieldGurdAngleRad);

			if (dot > thresholdDot)
			{
				VCU_LOG("防いだ!");

				// 盾で防いだときのSE
				Get<AudioManager>().Play(shieldGuardSE);

				// 盾で防いだ場合はHPを減らさない
				return;
			}

			VCU_LOG("防いでいない!");
		}

		// ダメージ適用前のHPを保存
		int32_t beforeHP = hp;

		if (jobStatus.maxHpBoost > 0.0f)
		{
			jobStatus.maxHpBoost -= damage;

			if (jobStatus.maxHpBoost >= 0.0f)
			{
				return;
			}
			else
			{
				hp += static_cast<uint32_t>(jobStatus.maxHpBoost);
			}
		}
		else
		{
			hp -= damage;
		}

		// HPが実際に減った場合だけSEを再生
		if (hp < beforeHP)
		{
			Get<AudioManager>().Play(enemyHitSE);
		}

		// HPが0未満にならないようにする
		if (hp < 0)
		{
			hp = 0;
		}
	}

	if (hp <= 0)
	{
		SetHelthState(HelthState_Dead);
	}
}

void Player::SetHelthState(
    const HelthState _state)
{
	if (helthState == _state)
	{
		return;
	}
	helthState = _state;

	switch (_state)
	{
	case HelthState_Live:
		Get<IMainCamera>(objMainCamera).SetCameraType(MainCameraType_TPS);
		break;

	case HelthState_Dead:
	{
		if (hasReviveChance)
		{
			HotBar& hotBar = Get<HotBar>(objHotbar);
			if (hotBar.CanRemoveConsumableItem() && hotBar.GetConsumableItemId() == ITEM_ID_MEDICAL_KIT)
			{
				// 医療キッドを持っているなら1個消費して復活
				hasReviveChance = false;  // 次のチャンスなし
				hotBar.RemoveConsumableItem();

				hp = 100;  // hp100にして生き返る
				SetHelthState(HelthState_Live);

				// 自動復活時のSE（重ねて再生）
				Get<AudioManager>().Play(resuscitationSE);
				Get<AudioManager>().Play(healSE, 0.3f);

				return;  // 生き返る
			}
		}

		// 死亡時のSE
		Get<AudioManager>().Play(deathSE);

		Get<IMainCamera>(objMainCamera).SetCameraType(MainCameraType_Ghost);

		// アイテムをふぁいやーする処理
		std::vector<ItemStack> itemStacks = GetHavingItem();
		for (auto& itemStack : itemStacks)
		{
			int r      = Random::GetRandom(1, 360);
			float rRad = DirectX::XM_PI / 180.0f * static_cast<float>(r);
			Get<EntitySystem>().Spawn(
			    itemStack.id,
			    transform.position + Vec3::Up(),
			    Vec3{ std::cosf(rRad), 2.0f, std::sinf(rRad) } * 5.0f);
		}
		ClearAllItem();
		break;
	}

	default:
		VCU_ASSERT("不正な生存ステータスですよ。");
		return;
	}
}

void Player::SetJob(
    const PlayerJobType _jobType)
{
	// 今のjobコンを消す
	GetScene().Destroy(objJobController);

	jobType = _jobType;

	switch (jobType)
	{
	case PlayerJobType_Healer:
		objJobController = GetScene().Instantiate<PlayerJobControllerHealer>();
		break;

	case PlayerJobType_Tank:
		objJobController = GetScene().Instantiate<PlayerJobControllerTank>();
		break;

	case PlayerJobType_Fighter:
		objJobController = GetScene().Instantiate<PlayerJobControllerFighter>();
		break;

	case PlayerJobType_Archer:
		objJobController = GetScene().Instantiate<PlayerJobControllerArcher>();
		break;

	default:
		VCU_ASSERT(false && "選択不可能な役職です。");
		return;
	}

	Get<IPlayerJobController>(objJobController).Start(Data());
}

void Player::MoveBody()
{
	transform.rotation = Quaternion::FromEuler(Vec3{
	    0.0f,
	    Get<IMainCamera>(objMainCamera).GetAngleY(),
	    0.0f,
	});

	// 入力取得
	AbstructInputSystem& inputSystem = Get<AbstructInputSystem>();
	auto pPlayerInput                = inputSystem.GetPlayerInput();

	Vec2 bodyMove = pPlayerInput->GetMoveBody();

	if (isOpenCraftUI)
	{
		bodyMove = Vec2::Zero();
	}

	float moveSpeed = jobStatus.moveSpeed;

	// カメラの向きを取得
	float angleY = Get<IMainCamera>(objMainCamera).GetAngleY();

	// カメラの向きから前方向を計算
	Vec3 forward = Vec3{ sinf(angleY), 0.0f, cosf(angleY) };

	// カメラの向きから右方向を計算
	Vec3 right = Vec3{ cosf(angleY), 0.0f, -sinf(angleY) };

	// 入力に応じて移動方向を計算
	Vec3 moveDirection = right * bodyMove.x + forward * bodyMove.y;

	// 地形に沿った移動
	Vec3 nextPosition = transform.position;
	nextPosition += moveDirection * moveSpeed + (jobStatus.moveVelocity * Get<DeltaTime>());

	nextPosition = Get<TerrainSystem>().ToSafePosition(nextPosition, Vec3::One() * radius);

	animSpeed = (moveDirection * moveSpeed + (jobStatus.moveVelocity * Get<DeltaTime>())).Length() / 0.1f;

	if (animSpeed > 0.01f)
	{
		animIndex = PlayerAnimType_Walk;

		// 反対方向への入力があったらアニメーションを反転する
		if (bodyMove.y < 0)
		{
			animSpeed *= -1.0f;
		}
	}
	else
	{
		animIndex = PlayerAnimType_Idle;
		animSpeed = 1.0f;
	}

	// --------------------------------
	// 足音SE
	// --------------------------------
	if (animIndex == PlayerAnimType_Walk && !isJumping)
	{
		footstepTimer += Get<DeltaTime>();

		if (footstepTimer >= FOOTSTEP_INTERVAL)
		{
			Get<AudioManager>().PlayFootstep(footstepSE);
			footstepTimer = 0.0f;
		}
	}
	else
	{
		// 足音を停止
		Get<AudioManager>().StopFootstep();

		// タイマーをリセット
		footstepTimer = 0.0f;
	}

	// TerrainSystemを取得
	auto& terrain = Get<TerrainSystem>();

	// 許容する傾斜の上限
	// 数値を大きくすると急な坂も登れる
	const float MAX_SLOPE = 0.7f;

	// 移動前の位置
	Vec3 currentPosition = transform.position;

	// ----------------------------------------
	// X方向の移動判定
	// ----------------------------------------
	Vec3 candidateX = transform.position;
	candidateX.x    = nextPosition.x;

	float currentHeightX    = terrain.GetHeight(currentPosition.x, currentPosition.z);
	float nextHeightX       = terrain.GetHeight(candidateX.x, candidateX.z);
	float moveDistanceX     = fabsf(candidateX.x - currentPosition.x);
	float heightDifferenceX = nextHeightX - currentHeightX;

	// 高さの変化が移動距離に対して大きすぎる場合は移動しない
	if (heightDifferenceX <= 0.0f || (moveDistanceX > 0.0001f && heightDifferenceX / moveDistanceX <= MAX_SLOPE))
	{
		transform.position.x = candidateX.x;
	}

	// ----------------------------------------
	// Z方向の移動判定
	// ----------------------------------------
	Vec3 candidateZ = transform.position;
	candidateZ.z    = nextPosition.z;

	float currentHeightZ    = terrain.GetHeight(transform.position.x, transform.position.z);
	float nextHeightZ       = terrain.GetHeight(candidateZ.x, candidateZ.z);
	float moveDistanceZ     = fabsf(candidateZ.z - transform.position.z);
	float heightDifferenceZ = nextHeightZ - currentHeightZ;

	if (heightDifferenceZ <= 0.0f || (moveDistanceZ > 0.0001f && heightDifferenceZ / moveDistanceZ <= MAX_SLOPE))
	{
		transform.position.z = candidateZ.z;
	}

	// 現在位置の地面の高さを取得
	float groundHeight = Get<TerrainSystem>().GetHeight(transform.position.x, transform.position.z);

	// ジャンプしていないときは地面に合わせる
	if (!isJumping)
	{
		if (transform.position.y - groundHeight > 0.1f)
		{
			isJumping = true;
		}
		else if (transform.position.y - groundHeight > 0.0f)
		{
			transform.position.y = groundHeight;
		}
	}

	// ジャンプしていないときは地面の高さに合わせる
	if (!isJumping)
	{
		transform.position.y = groundHeight;
	}

	// --------------------------------
	// ジャンプ処理
	// --------------------------------
	float deltaTime = Get<DeltaTime>();

	// ジャンプボタンを押した瞬間
	if (pPlayerInput->IsJumpBegin() && !isJumping)
	{
		// ジャンプ音を再生
		Get<AudioManager>().PlayJump(jumpSE);

		jumpVelocity = JUMP_POWER;
		isJumping    = true;
	}

	// ボタンを離した瞬間
	// 上昇中なら上向きの速度を弱める
	if (pPlayerInput->IsJumpEnd() && jumpVelocity > 0.0f)
	{
		jumpVelocity *= JUMP_CUT_RATE;
	}

	// 上昇・下降処理
	if (isJumping)
	{
		// 重力を適用
		jumpVelocity -= GRAVITY * deltaTime;

		// Y座標を更新
		transform.position.y += jumpVelocity * deltaTime;

		// 地面に着地したら停止
		if (transform.position.y <= groundHeight)
		{
			transform.position.y = groundHeight;
			jumpVelocity         = 0.0f;
			isJumping            = false;

			Get<AudioManager>().PlayLanding(landingSE);
		}

		if (jumpVelocity < 0.0f)
		{
			animIndex = PlayerAnimType_FallBig;
			animSpeed = 1.0f;
		}
		else
		{
			animIndex = PlayerAnimType_Fall;
			animSpeed = 1.0f;
		}
	}
	else
	{
	}

	// MEMO: PlayerHand側に処理を移動しました。
	// 手の更新をする
	Get<PlayerHand>(objPlayerHand).Update(Data());
}

void Player::DeadAnim()
{
	if (liveStatus.dieAnimTimeSec > 0.0f)
	{
		liveStatus.dieAnimTimeSec -= Get<DeltaTime>();

		animIndex = PlayerAnimType_Die;
		animSpeed = 1.0f;

		if (liveStatus.dieAnimTimeSec <= 0.0f)
		{
			liveStatus.dieAnimTimeSec = 0.0f;

			animIndex = PlayerAnimType_Die;
			animSpeed = 0.0f;

			Get<PlayerHand>(objPlayerHand).SetItem(0);
		}
	}
	else
	{
		animIndex = PlayerAnimType_Die;
		animSpeed = 0.0f;
	}
}

void Player::Respawn(
    const int32_t _hp)
{
	// HPを回復
	hp = _hp;

	// 生存状態に変更
	SetHelthState(HelthState_Live);

	// 蘇生SEを再生
	Get<AudioManager>().Play(resuscitationSE);

	// 蘇生エフェクトを再生
	GetScene().Instantiate<OnceEffectObject>("Effect/Resurrection.efkefc", transform.position);
}

void Player::GiveItem(
    const ItemId _itemId,
    const Vec3 _fromPosition)
{
	// 本当に取得可能な距離かを計測する
	if ((_fromPosition - transform.position).Length() > entityPickupRadiusOnNetwork)
	{
		// 取得できない距離なら無視する
		return;
	}

	const ItemInfo ITEM_INFO = Get<ItemSystem>().GetInfo(_itemId);
	if (ITEM_INFO._type == ItemType::EnemyAttack)  // 敵の攻撃ならダメージを
	{
		GetScene().Instantiate<DebugPoint>(_fromPosition);
		Damaged(ITEM_INFO._damageForEnemy, _fromPosition);
		// エフェクト再生していく
		// ダメージエンティティからプレイヤーへの方向を取得。Y成分を除いた水平方向。
		Vec3 horizontalMask{ 1, 0, 1 };
		Vec3 eyePosition{ DirectX::XMVectorMultiply(_fromPosition, horizontalMask) };
		Vec3 focusPosition{ DirectX::XMVectorMultiply(transform.position, horizontalMask) };

		if ((focusPosition - eyePosition).Length() > FLT_EPSILON)
		{

			Quaternion toPlayer = Quaternion::FromLookAtQuaternion(eyePosition, focusPosition, Vec3::Up());
			// エフェクトに座標、向きを指定して再生
			GetScene().Instantiate<OnceEffectObject>("Effect/PlayerDamaged.efkefc", transform.position, toPlayer);
		}
	}
	else if (
	    ITEM_INFO._type == ItemType::PlayerAttackArrow || ITEM_INFO._type == ItemType::PlayerAttackSword ||
	    ITEM_INFO._type == ItemType::PlayerAttackTool)
	{
	}
	else
	{
		// それ以外なら基本的にホットバーかバックパックへ
		TryAddItem(_itemId);
	}
}

void Player::RegisterStates(
    StateRegistry& registry) const
{
	registry.Register("hp", hp);
	registry.Register("helthState", helthState);
	registry.Register("animIndex", animIndex);
	registry.Register("animSpeed", animSpeed);
}

Vec3 Player::GetPosition() const
{
	return transform.position;
}

float Player::GetAngleY() const
{
	return Vec3{ transform.rotation.ToEuler() }.y;
}

void Player::UpdatePickNearestItem()
{
	if (helthState != HelthState_Live)
	{
		return;  // 生きていないなら取れないよ！！！
	}
	GameObject objPick = Get<EntitySystem>().PickNearest(transform.position, entityPickupRadius);

	if (!objPick.IsEmpty() && IsShownGiftRequestSelector())
	{
		ShowGiftRequestSelector();
	}
}

void Player::TryAddItem(
    ItemId _id)
{
	/// ----------------------------------------------
	/// 今のjobで、引数のアイテムを追加できるか確認
	/// ----------------------------------------------

	ItemInfo info = Get<ItemSystem>().GetInfo(_id);

	bool playerCanUse = (info.canUseJobType == PlayerJobType_Max || info.canUseJobType == jobType);

	if (playerCanUse == false && filterAddItemOnJob)
	{
		SpawnItem(_id);
		return;
	}

	/// ---------------------------
	/// ホットバーに追加できるか確認
	/// ---------------------------

	ItemStack itemStack{};
	HotBar& hotbar = Get<HotBar>(objHotbar);

	if (hotbar.TrySetItem(_id))
	{
		// アイテム入手SE
		Get<AudioManager>().Play(obtainItemSE);
		return;
	}
	else if (hotbar.SwapItem(itemStack, _id))
	{
		if (itemStack.id != EMPTY_ITEM_ID)
		{
			for (int i = 0; i < itemStack.count; i++)
			{
				SpawnItem(itemStack.id);
			}
		}

		// アイテム入手SE
		Get<AudioManager>().Play(obtainItemSE);
		return;
	}

	/// ---------------------------
	/// バッグに追加できるか確認
	/// ---------------------------

	PlayerBag& bag = Get<PlayerBag>(objPlayerBag);

	if (bag.CanAddItem(_id))
	{
		bag.AddItem(_id);

		// アイテム入手SE
		Get<AudioManager>().Play(obtainItemSE);
	}
	// 追加できないなら、エンティティとして前方に放り出す
	else
	{
		SpawnItem(_id);
	}
}

void Player::SpawnItem(
    ItemId _id)
{
	Get<EntitySystem>().Spawn(
	    _id,
	    transform.position + Vec3::Up() * 2.0f,
	    transform.Forward() * 3.0f + Vec3::Up() * 2.0f);

	VCU_LOG("objPawn");
}

void Player::UpdateGiftRequestSelector()
{
	auto pPlayerInput = Get<AbstructInputSystem>().GetPlayerInput();
	if (pPlayerInput->IsMessageBegin())
	{
		if (objGiftRequestSelector.IsEmpty())
		{
			ShowGiftRequestSelector();
		}
		else
		{
			giftRequestSelectorPreviousDirection =
			    Get<GiftRequestSelector>(objGiftRequestSelector).GetSelectorDirection();
			GetScene().Destroy(objGiftRequestSelector);
		}
	}
	else
	{
		if (IsShownGiftRequestSelector())
		{
			if (pPlayerInput->IsInteractBegin())
			{
				std::optional<ItemId> selectedItemId =
				    Get<GiftRequestSelector>(objGiftRequestSelector).TryGetSelectedItemId();
				if (selectedItemId.has_value())  // 選択されているアイテムIdがある！
				{
					if (Get<PlayerBag>(objPlayerBag).DiscardItem(*selectedItemId))
					{
						SpawnItem(*selectedItemId);

						// アイテムを捨てたときのSE
						Get<AudioManager>().Play(lostWeaponSE);
					}
				}

				ShowGiftRequestSelector();
			}
		}
	}
}

void Player::ShowGiftRequestSelector()
{
	if (!objGiftRequestSelector.IsEmpty())
	{
		giftRequestSelectorPreviousDirection = Get<GiftRequestSelector>(objGiftRequestSelector).GetSelectorDirection();
		GetScene().Destroy(objGiftRequestSelector);
	}

	std::vector<GiftRequestSelectItemInfo> itemsInfo{};

	static const ItemId CHECK_ITEM_IDS[]{ 7, 8, 10, 14 };

	for (auto itemId : CHECK_ITEM_IDS)
	{
		int count = Get<PlayerBag>(objPlayerBag).GetItemCount(itemId);
		if (count <= 0)
		{
			continue;
		}
		itemsInfo.emplace_back(itemId, count);
	}

	objGiftRequestSelector =
	    GetScene().Instantiate<GiftRequestSelector>(giftRequestSelectorPreviousDirection, std::move(itemsInfo));
}

std::vector<ItemStack> Player::GetHavingItem()
{
	auto bagItems    = Get<PlayerBag>(objPlayerBag).GetItemStacks();
	auto hotBarItems = Get<HotBar>(objHotbar).GetAllSlotItem();
	bagItems.insert(bagItems.end(), hotBarItems.begin(), hotBarItems.end());
	return bagItems;
}

void Player::ClearAllItem()
{
	Get<PlayerBag>(objPlayerBag).ClearItems();
	Get<HotBar>(objHotbar).ClearAllSlotItem();
}
