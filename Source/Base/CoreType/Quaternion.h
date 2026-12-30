
#pragma once

#include <DirectXMath.h>
#include <algorithm>
#include <cmath>

namespace cha
{
	/// @brief 四元数
	struct Quaternion : DirectX::XMFLOAT4
	{
		/// @brief ジンバルロック回避のためのしきい値
		static constexpr float GIMBAL_LOCK_THRESHOLD = 0.0001f;

		/// @brief 単位Quaternionで初期化
		Quaternion() noexcept :
		    XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f)
		{
		}

		/// @brief XMFLOAT4のコンストラクタを引き継ぐ
		using DirectX::XMFLOAT4::XMFLOAT4;

		/// @brief XMVECTORからコピー
		Quaternion(
		    const DirectX::XMVECTOR& _v) noexcept
		{
			DirectX::XMStoreFloat4(this, _v);
		}

		/// @brief XMVECTORへ暗黙的にキャスト
		operator DirectX::XMVECTOR() const noexcept
		{
			return DirectX::XMLoadFloat4(this);
		}

		/// @brief オイラー角へ変換
		/// @return pitch, yaw, roll, 0
		DirectX::XMVECTOR ToEuler() const
		{
			using namespace DirectX;

			// 正規化してから変換
			XMVECTOR q = XMQuaternionNormalize(*this);

			XMMATRIX m = XMMatrixRotationQuaternion(q);

			XMFLOAT4X4 mat{};
			XMStoreFloat4x4(&mat, m);

			// asinの入力範囲を保証
			float sinPitch = std::clamp(-mat._32, -1.0f, 1.0f);

			float pitch = asinf(sinPitch);
			float yaw   = 0.0f;
			float roll  = 0.0f;

			if (fabsf(cosf(pitch)) > GIMBAL_LOCK_THRESHOLD)
			{
				yaw  = atan2f(mat._31, mat._33);
				roll = atan2f(mat._12, mat._22);
			}
			else
			{
				// ジンバルロック時はYawを0に固定
				roll = atan2f(-mat._21, mat._11);
			}

			return XMVectorSet(pitch, yaw, roll, 0.0f);
		}

		/// @brief 正規化
		Quaternion Normalize() const
		{
			return XMQuaternionNormalize(*this);
		}

		/// @brief オイラー角から生成
		/// @param _euler pitch, yaw, roll
		static Quaternion FromEuler(
		    const DirectX::XMVECTOR& _euler)
		{
			DirectX::XMFLOAT3 euler{};

			DirectX::XMStoreFloat3(&euler, _euler);

			return DirectX::XMQuaternionRotationRollPitchYaw(euler.x, euler.y, euler.z);
		}

		/// @brief 単位Quaternionを取得
		static Quaternion Identity()
		{
			return DirectX::XMQuaternionIdentity();
		}

		/// @brief LookAtからQuaternionを生成
		static Quaternion FromLookAtQuaternion(
		    const DirectX::XMVECTOR& _eyePosition,
		    const DirectX::XMVECTOR& _focusPosition,
		    const DirectX::XMVECTOR& _upDirection)
		{
			using namespace DirectX;

			XMMATRIX viewMatrix = XMMatrixLookAtLH(_eyePosition, _focusPosition, _upDirection);

			// View -> World
			XMMATRIX worldMatrix = XMMatrixInverse(nullptr, viewMatrix);

			// 平行移動・スケール・回転を分離
			XMVECTOR scale;
			XMVECTOR rotation;
			XMVECTOR translation;

			if (!XMMatrixDecompose(&scale, &rotation, &translation, worldMatrix))
			{
				return Identity();
			}

			return XMQuaternionNormalize(rotation);
		}

		/// @brief 球面線形補間
		static Quaternion Slerp(
		    const Quaternion& _start,
		    const Quaternion& _end,
		    float _t)
		{
			return DirectX::XMQuaternionSlerp(_start, _end, std::clamp(_t, 0.0f, 1.0f));
		}

		/// @brief Quaternionの乗算
		Quaternion& operator*=(
		    const Quaternion& _other)
		{
			DirectX::XMStoreFloat4(this, DirectX::XMQuaternionMultiply(*this, _other));

			return *this;
		}

		/// @brief 角度と回転軸から生成
		static Quaternion FromAngleAxis(
		    float _angle,
		    const DirectX::XMVECTOR& _axis)
		{
			using namespace DirectX;

			// 回転軸を正規化
			float lengthSq = XMVectorGetX(XMVector3LengthSq(_axis));

			if (lengthSq < 1e-8f)
				return Identity();

			XMVECTOR axis = XMVector3Normalize(_axis);

			return XMQuaternionRotationAxis(axis, _angle);
		}

		/// @brief 角度と回転軸から生成
		static Quaternion FromAngleAxis(
		    float _angle,
		    const DirectX::XMFLOAT3& _axis)
		{
			return FromAngleAxis(_angle, DirectX::XMLoadFloat3(&_axis));
		}
	};

	/// @brief Quaternionの乗算
	inline Quaternion operator*(
	    Quaternion _left,
	    const Quaternion& _right)
	{
		return _left *= _right;
	}

}  // namespace cha
