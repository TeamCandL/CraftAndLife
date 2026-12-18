#include "pch\pch.h"
#include "TitleCamera.h"

#include <Game/Common/GameManager.h>
#include <Game/System/CameraSystem.h>
#include <Base/Manager/LightManager.h>
#include <Base/Manager/FogManager.h>

void TitleCamera::Start()
{
	Get<FogManager>().SetConfig(80.0f, 220.0f, Color{ 0.6f, 0.7f, 0.8f });

	angle = GameManager::backgroundCameraAngle;

	CameraSystem& cameraSystem = Get<CameraSystem>();
	auto& cameraTransform      = cameraSystem.Data().transform;

	// カメラの初期位置と向き
	const float RADIUS = 120.0f;
	const float HEIGHT = 35.0f;

	cameraTransform.position = Vec3{ std::sin(angle) * RADIUS, HEIGHT, std::cos(angle) * RADIUS };

	// マップの中心を見る
	cameraTransform.rotation = Quaternion::FromEuler(Vec3{ 0.0f, angle + DirectX::XM_PI, 0.0f });
}

void TitleCamera::Update()
{
	const float ROTATION_TIME = 180.0f;
	const float RADIUS        = 120.0f;
	const float HEIGHT        = 20.0f;

	angle += DirectX::XM_2PI / ROTATION_TIME * Get<DeltaTime>();

	if (angle >= DirectX::XM_2PI)
	{
		angle -= DirectX::XM_2PI;
	}

	CameraSystem& cameraSystem = Get<CameraSystem>();
	auto& cameraTransform      = cameraSystem.Data().transform;

	// Y軸を中心に円運動
	cameraTransform.position = Vec3{ std::sin(angle) * RADIUS, HEIGHT, std::cos(angle) * RADIUS };

	// マップの中心を向く
	cameraTransform.rotation = Quaternion::FromEuler(Vec3{ 0.0f, angle + DirectX::XM_PI, 0.0f });

	GameManager::backgroundCameraAngle = angle;

	Get<LightManager>().SetPosition(cameraTransform.Forward() * 60 + cameraTransform.position);
}