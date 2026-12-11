#include "pch\pch.h"
#include "CharacterSystem.h"
#include "GroundSystem.h"

void CharacterSystem::Update()
{
	const float dt = Get<DeltaTime>();
	if (dt <= 0.0f)
	{
		return;
	}

	auto view         = GetView<Transform, Character>();
	ITerrain& terrain = Get<GroundSystem>();

	view.ForEach(
	    [dt, &terrain](IObject& _object, Transform& _transform, Character& _character)
	    {
		    // 1. 経過時間の更新
		    _character.jumpElapsedTimeSec += dt;

		    // 2. 現在位置の地形高さを取得し、接地チェック・着地処理
		    const float groundHeight = terrain.GetHeight(_transform.position.x, _transform.position.z);
		    const bool isGrounded =
		        (_transform.position.y <= groundHeight + GROUND_SNAP_EPSILON) && (_character.velocityCurr.y <= 0.0f);

		    if (isGrounded)
		    {
			    if (_character.airborneTimeSec > 0.0f)
			    {
				    // 空中から着地した瞬間の処理
				    _character.airborneTimeSec = 0.0f;
			    }
			    if (_character.velocityCurr.y < 0.0f)
			    {
				    _character.velocityCurr.y = 0.0f;
			    }
		    }
		    else
		    {
			    _character.airborneTimeSec = (std::max)(0.0f, _character.airborneTimeSec) + dt;
		    }

		    // 3. ジャンプバッファ判定＆ジャンプ初速の加算
		    if (isGrounded && _character.HasJumpBuffer())
		    {
			    const float height  = (std::max)(0.0f, _character.jumpHeight);
			    const float gravity = (std::max)(0.0001f, _character.gravityPerSec);

			    // 目標高さ jumpHeight に到達するための上向き初速: v0 = sqrt(2 * g * h)
			    const float jumpSpeed     = std::sqrt(2.0f * gravity * height);
			    _character.velocityCurr.y = jumpSpeed;

			    _character.airborneTimeSec = 0.0001f;  // 飛び上がった状態にする
			    _character.ConsumeJumpBuffer();        // 同じ入力での二重ジャンプ防止
		    }

		    // 4. 水平移動速度の反映
		    const Vec3 desiredHorizontalVel = _character.moveVelocity;
		    _character.velocityCurr.x       = desiredHorizontalVel.x;
		    _character.velocityCurr.z       = desiredHorizontalVel.z;

		    // 5. 重力の適用（空中時）
		    if (!isGrounded)
		    {
			    _character.velocityCurr.y -= _character.gravityPerSec * dt;
		    }

		    // 6. 空気抵抗による減速（1秒間あたりの減速量として扱う場合）
		    if (_character.dragForcePerSec > 0.0f)
		    {
			    const float speed = _character.velocityCurr.Length();
			    if (speed > 0.0001f)
			    {
				    const float decel       = _character.dragForcePerSec * dt;
				    const float nextSpeed   = (std::max)(0.0f, speed - decel);
				    _character.velocityCurr = (_character.velocityCurr / speed) * nextSpeed;
			    }
		    }

		    // 7. Transform への座標反映と地形高さへのクランプ
		    _transform.position += _character.velocityCurr * dt;

		    const float nextGroundHeight = terrain.GetHeight(_transform.position.x, _transform.position.z);
		    if (_transform.position.y < nextGroundHeight && _character.velocityCurr.y <= 0.0f)
		    {
			    _transform.position.y      = nextGroundHeight;
			    _character.velocityCurr.y  = 0.0f;
			    _character.airborneTimeSec = 0.0f;
		    }

		    // 親子階層がある場合は UpdateFamily()、単体なら UpdateSelf() を利用
		    if (!_transform.parent.IsEmpty())
		    {
			    _transform.UpdateFamily();
		    }
		    else
		    {
			    _transform.UpdateSelf();
		    }

		    // 次フレームに向けて入力方向をクリア（毎フレーム Move() が呼ばれる前提の場合）
		    _character.moveVelocity = Vec3{};
	    });
}
