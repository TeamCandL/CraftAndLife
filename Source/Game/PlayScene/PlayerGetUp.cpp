#include "pch\pch.h"
#include "PlayerGetUp.h"
#include "Player.h"

void PlayerGetUp::Start()
{
	/// 横たわる
	/// offset -88.0, 0.1,-91.0
	/// angles -1.4, 0.245, -0.359
	///
	/// animindex 25　上半身だけ起き上がる
	/// offset -88.0, 0.1, -91.0
	///
	/// animindex 26 上半身起き上がった状態で右に首振り
	/// animindex 27 上半身起きあがった状態で左に首振り
	/// 上記ともにアニメーション時間は0.333f
	/// 0.15fまでの時間を上記ともに再生後、見渡しで左右を見渡す
	///
	/// この後に立つ
	/// animindex 28 助走をつける
	/// animspeed 0.40f
	/// currenttime 0～0.3end
	///
	/// 0.0～0.1かけて
	/// angle -0.1f
	/// その後に0に戻す
	///
	/// currenttime 0.3fの時に
	/// y=0.3, z=pos.z+1.0f
	/// animindex 1 アイドル
	/// animspeed 0.0f
	/// currenttime 0.0freset
	///

	phase = GetUpPhase::None;
}

void PlayerGetUp::Update(
    PlayerData& _playerData)
{
	if (Get<InputSystem>().GetKeyDown(KeyCode::U))
	{
		isGetUpPlaying = true;
		phase          = GetUpPhase::UpperBodyRaise;

		headElapsedTime       = 0.0f;
		isHeadAnimation       = false;
		isSetAnimTime         = false;
		_playerData.animSpeed = 0.5f;
	}
	if (isGetUpPlaying)
	{
		GetUpAnimation(_playerData);
	}
	else
	{
		// まだ起き上がる工程が始まっていない場合は横たわる姿勢を維持する
		SetLyingPose(_playerData);
	}
}

void PlayerGetUp::Draw() {}

void PlayerGetUp::DrawShadowMap() {}

void PlayerGetUp::RegisterAnimation(
    PlayerData& _playerData)
{
	auto& transformAnimator = _playerData.transformAnimator;
	Vec3 position           = _playerData.transform.position;
	Vec3 scale              = _playerData.transform.scale;

	Vec3 defaultPosition = position;

	// 横たわる姿勢
	transformAnimator.animations["lying"] = {
		TransformAnimationKey{ 0.0f,
		                       Vec3{ position },
		                       Quaternion::FromEuler(Vec3{ -1.4f, 0.0f, 0.0f }),
		                       Vec3{ scale } },
	};

	// 上半身だけ起き上がるアニメーション
	transformAnimator.animations["upperBodyRaise"] = {
		TransformAnimationKey{ 0.0f,
		                       Vec3{ position },
		                       Quaternion::FromEuler(Vec3{ -1.4f, 0.0f, 0.0f }),
		                       Vec3{ scale } },
		TransformAnimationKey{ 0.3f,
		                       Vec3{ position },
		                       Quaternion::FromEuler(Vec3{ -1.2f, 0.0f, 0.0f }),
		                       Vec3{ scale } },
		TransformAnimationKey{ 0.8f, Vec3{ position }, Quaternion::FromEuler(Vec3{ 0.0f, 0.0f, 0.0f }), Vec3{ scale } },
	};

	// 立ち上がりのアニメーション
	transformAnimator.animations["standUp"] = {
		TransformAnimationKey{ 0.0f, Vec3{ position }, Quaternion::FromEuler(Vec3{ 0.0f, 0.0f, 0.0f }), Vec3{ scale } },
		TransformAnimationKey{ 0.1f,
		                       Vec3{ position },
		                       Quaternion::FromEuler(Vec3{ -0.1f, 0.0f, 0.0f }),
		                       Vec3{ scale } },
		TransformAnimationKey{ 0.3f,
		                       Vec3{ position.x, position.y + 0.3f, position.z + 1.0f },
		                       Quaternion::FromEuler(Vec3{ 0.0f, 0.0f, 0.0f }),
		                       Vec3{ scale } },
		TransformAnimationKey{ 0.6f,
		                       Vec3{ position.x, defaultPosition.y, position.z + 1.0f },
		                       Quaternion::FromEuler(Vec3{ 0.0f, 0.0f, 0.0f }),
		                       Vec3{ scale } },
	};
}

void PlayerGetUp::GetUpAnimation(
    PlayerData& _playerData)
{
	switch (phase)
	{
	case GetUpPhase::None:
		SetLyingPose(_playerData);
		break;
	case GetUpPhase::UpperBodyRaise:
		UpdateTurnHead(_playerData);
		UpdateUpperBodyRaise(_playerData);
		break;
	case GetUpPhase::LookAround:
		UpdateLookAround(_playerData);
		break;
	case GetUpPhase::StandUp:
		UpdateStandUp(_playerData);
		break;
	case GetUpPhase::Complete:
		_playerData.animSpeed                       = 1.0f;
		_playerData.transformAnimator.playAnimation = "";
		isGetUp                                     = true;
		break;
	default:
		break;
	}
}

void PlayerGetUp::SetLyingPose(
    PlayerData& _playerData)
{
	auto& animator = _playerData.transformAnimator;

	if (animator.playAnimation == "lying")
	{
		return;
	}

	// _playerData.transform.scale = Vec3::One() * 200.0f;
	animator.playingTimeSec = 0.0f;
	animator.playAnimation  = "lying";
}

void PlayerGetUp::UpdateTurnHead(
    PlayerData& _playerData)
{
	// アニメーションの時間は0.3～0.5まで
	//  頭のアニメーション開始まで待機
	headElapsedTime += Get<DeltaTime>();

	if (!isHeadAnimation && headElapsedTime >= HEAD_START_TIME)
	{
		_playerData.animIndex = PlayerAnimType_Yes;
		_playerData.animSpeed = 0.5f;

		isHeadAnimation = true;
		isSetAnimTime   = true;
		startAnimTime   = HEAD_START_TIME;
	}

	if (isHeadAnimation &&
	    headElapsedTime >=
	        0.43f)  // アニメーションタイプのアニメーションの補完率をいじれたら少しは自然になるような気がする
	{
		_playerData.animIndex = PlayerAnimType_PourRight;
	}
}

void PlayerGetUp::UpdateUpperBodyRaise(
    PlayerData& _playerData)
{
	auto& animator = _playerData.transformAnimator;

	// アニメーション開始
	if (animator.playAnimation != "upperBodyRaise")
	{
		animator.playingTimeSec = 0.0f;
		animator.playAnimation  = "upperBodyRaise";
		animator.isFinished     = false;
	}

	if (animator.isFinished)
	{
		phase                       = GetUpPhase::LookAround;
		lookLeft                    = true;
		startAnimTime               = 0.0f;
		_playerData.currentAnimTime = 0.0f;
		_playerData.animSpeed       = 0.5f;
	}
}

void PlayerGetUp::UpdateLookAround(
    PlayerData& _playerData)
{
	float currentAnimTime = _playerData.currentAnimTime;

	VCU_LOG("現在のカレントタイム currentTime={} :", currentAnimTime);

	if (lookLeft)
	{
		_playerData.animIndex = 27;
		if (!reverseAnim && currentAnimTime >= 0.15f)
		{
			reverseAnim = true;
			_playerData.animSpeed *= -1.0f;
		}
	}

	if (lookRight)
	{
		_playerData.animIndex = 26;
		if (!reverseAnim && currentAnimTime >= 0.20f)
		{
			reverseAnim = true;
			_playerData.animSpeed *= -1.0f;
		}
	}

	// 逆アニメーションが完了したらlookLeftをfalseにしてlookRightをtrueにする
	if (reverseAnim && currentAnimTime <= 0.05f)
	{
		reverseAnim = false;
		_playerData.animSpeed *= -1.0f;
		lookLeft  = !lookLeft;
		lookRight = !lookRight;
		LookAroundAnimCount++;
	}

	if (LookAroundAnimCount > 3)
	{
		phase = GetUpPhase::StandUp;
	}
}

void PlayerGetUp::UpdateStandUp(
    PlayerData& _playerData)
{
	UpdateStandUpAnimType(_playerData);
	UpdateStandUpTransform(_playerData);
}

void PlayerGetUp::UpdateStandUpAnimType(
    PlayerData& _playerData)
{
	if (!isStandUpAnimStarted)
	{
		_playerData.animIndex = 28;
		_playerData.animSpeed = 0.4f;
		isStandUpAnimStarted  = true;
	}

	if (_playerData.currentAnimTime >= 0.2f && !isStandUpAnimFinished)
	{
		_playerData.animIndex       = 1;
		_playerData.animSpeed       = 0.0f;
		_playerData.currentAnimTime = 0.0f;
		isStandUpAnimFinished       = true;

		phase = GetUpPhase::Complete;
	}
}

void PlayerGetUp::UpdateStandUpTransform(
    PlayerData& _playerData)
{
	if (!isStandUpStarted)
	{
		_playerData.transformAnimator.playAnimation  = "standUp";
		_playerData.transformAnimator.playingTimeSec = 0.0f;
		isStandUpStarted                             = true;
	}
}
