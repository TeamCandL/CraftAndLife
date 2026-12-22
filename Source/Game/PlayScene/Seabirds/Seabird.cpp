#include "pch\pch.h"
#include "Seabird.h"
#include <Game/System/GroundSystem.h>
#include "SeabirdBullet.h"

void Seabird::Update()
{
	transform.position += transform.Forward() * CONFIG.MOVE_SPEED_PER_SEC * Get<DeltaTime>();

	flightHeight = transform.position.y - (Get<GroundSystem>().GetHeight(transform.position.x, transform.position.z));
	distanceToTarget = (Get<Transform>(objTarget).position - transform.position).Length();
}

void Seabird::UpdateInput(
    const SeabirdInputData& _data)
{
	Vec3 dirToTarget{};
	if (objTarget.IsEmpty())
	{
		dirToTarget = transform.Forward();
	}
	else
	{
		dirToTarget = (Get<Transform>(objTarget).position - transform.position).Normalize();
	}

	if (_data.onFire && false)
	{
		float dot = DirectX::XMVectorGetX(DirectX::XMVector3Dot(transform.Forward(), dirToTarget));
		if (dot >= CONFIG.MIN_FIRE_DOT)
		{
			Fire();  // 射撃を許可！Fire!!!
		}
	}

	if (_data.pressedToward)
	{
		transform.rotation = Quaternion::Slerp(
		    transform.rotation,
		    Quaternion::FromLookAtQuaternion(transform.position, transform.position + dirToTarget, Vec3::Up()),
		    CONFIG.SLERP_RATIO);
	}

	if (_data.pressedAway)
	{
		transform.rotation = Quaternion::Slerp(
		    transform.rotation,
		    Quaternion::FromLookAtQuaternion(transform.position, transform.position - dirToTarget, Vec3::Up()),
		    CONFIG.SLERP_RATIO);
	}

	const float deltaTime = Get<DeltaTime>();

	Quaternion& rotation = transform.rotation;

	// --------------------------------
	// 1. 機体のローカル軸で回転
	// --------------------------------

	Quaternion rollQ = DirectX::XMQuaternionRotationAxis(
	    Vec3::Forward(),
	    _data.pressedRotation.x * CONFIG.ROTATION_ROLL_SPEED_PER_SEC * deltaTime);

	Quaternion pitchQ = DirectX::XMQuaternionRotationAxis(
	    Vec3::Right(),
	    _data.pressedRotation.y * CONFIG.ROTATION_SPEED_PER_SEC * deltaTime);

	rotation = DirectX::XMQuaternionMultiply(rollQ, rotation);

	rotation = DirectX::XMQuaternionMultiply(pitchQ, rotation);

	rotation = rotation.Normalize();

	// --------------------------------
	// 2. Rollの自動水平補正
	// --------------------------------

	if (fabsf(_data.pressedRotation.x) < 0.05f && fabsf(_data.pressedRotation.y) < 0.05f)
	{
		// 現在の機体の正面方向
		Vec3 forward = DirectX::XMVector3Rotate(Vec3::Forward(), rotation);

		// 水平方向に投影
		Vec3 horizontalForward = DirectX::XMVectorSet(forward.x, 0.0f, forward.z, 0.0f);

		const float lengthSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(horizontalForward));

		if (lengthSq > 0.0001f)
		{
			horizontalForward = DirectX::XMVector3Normalize(horizontalForward);

			// 正面方向を維持した水平姿勢
			Quaternion targetRotation = Quaternion::FromLookAtQuaternion(
			    transform.position,
			    transform.position + horizontalForward,
			    Vec3::Up());

			// フレームレートに依存しない補間
			const float t = 1.0f - expf(-CONFIG.SLERP_RATIO_AUTO_ROLL * deltaTime);

			rotation = Quaternion::Slerp(rotation, targetRotation, t).Normalize();
		}
	}
}

void Seabird::UpMove()
{
	transform.rotation = Quaternion::Slerp(
	    transform.rotation,
	    Quaternion::FromEuler(Vec3{ -DirectX::XM_PIDIV2, 0.0f, 0.0f }),
	    CONFIG.SLERP_RATIO);
}

void Seabird::Draw()
{
	// シェーダーを設定
	Get<Dx11Manager>().SetShader(shader);

	// ワールド変換情報を設定
	Get<Dx11Manager>().SetMaterial(transform.GetMaterial());

	//// モデルを描画
	model.Get().Draw(Get<DeltaTime>(), 0);

	// モデルの各パーツを描画
	const auto& subParts{ model.Get().subParts };

	for (const auto& parts : subParts)
	{
		Get<Dx11Manager>().SetSurface(parts.mesh);
		Get<Dx11Manager>().SetMaterial(parts.material);
		Get<Dx11Manager>().SetMaterial(parts.transformMaterial);
		Get<Dx11Manager>().Draw();
	}
}

void Seabird::DrawShadowMap()
{
	Get<Dx11Manager>().SetShader(shadowShader);
	Get<Dx11Manager>().SetMaterial(transform.GetMaterial());

	const auto& subParts{ model.Get().subParts };
	for (const auto& parts : subParts)
	{
		Get<Dx11Manager>().SetSurface(parts.mesh);
		Get<Dx11Manager>().SetMaterial(parts.material);
		Get<Dx11Manager>().SetMaterial(parts.transformMaterial);
		Get<Dx11Manager>().Draw();
	}
}

void Seabird::Fire()
{
	GetScene().Instantiate<SeabirdBullet>(transform.position, transform.Forward() * 50.0f);
}
