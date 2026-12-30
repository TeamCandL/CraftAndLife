#include "pch\pch.h"
#include "SeabirdPlayer.h"
#include <Game/System/AbstructInputSystem.h>
#include "SeabirdRecorder.h"
#include <Game/PlayScene/Seabirds/Seabird.h>

void SeabirdPlayer::Start()
{
	objRecorder = GetScene().Instantiate<SeabirdRecorder>();
	objTarget   = GetScene().Instantiate<Seabird>(Vec3{ 0, 20, -10 });

	Get<Seabird>(objTarget).SetTarget(objNPC);               // 標的を設定
	Get<SeabirdRecorder>(objRecorder).SetTarget(objTarget);  // こっちは録画対象を設定
}

void SeabirdPlayer::Update()
{
	auto pPlayerInput = Get<AbstructInputSystem>().GetPlayerInput();

	if (pPlayerInput)
	{
		Get<SeabirdRecorder>(objRecorder)
		    .UpdateInput({
		        .onFire          = pPlayerInput->IsActionBegin(),
		        .pressedToward   = pPlayerInput->IsJump(),
		        .pressedAway     = pPlayerInput->IsInteract(),
		        .pressedRotation = { -pPlayerInput->GetMoveBody().x, pPlayerInput->GetMoveBody().y },
		    });
	}

	Transform& seabirdTransform = Get<Transform>(objTarget);
	Transform& cameraTransform  = Get<CameraSystem>().Data().transform;

	// 少し後ろにいく
	cameraTransform.position =
	    seabirdTransform.position + seabirdTransform.Up() * 3.0f + seabirdTransform.Back() * 10.0f;

	// 機体前方にフォーカス
	cameraTransform.rotation = Quaternion::FromLookAtQuaternion(
	    cameraTransform.position,
	    seabirdTransform.position + seabirdTransform.Forward() * 30.0,
	    seabirdTransform.Up());

	if (pPlayerInput)
	{
		Vec2 cameraMove = pPlayerInput->GetMoveCamera();
		cameraMove.y *= -DirectX::XM_PIDIV2;
		cameraMove.x *= DirectX::XM_PI;

		if (cameraMove.Length() >= 0.05f)
		{
			cameraTransform.rotation *= Quaternion::FromEuler({ cameraMove.y, cameraMove.x, 0.0f });
		}
	}

	Get<LightManager>().SetPosition(cameraTransform.position);
}
