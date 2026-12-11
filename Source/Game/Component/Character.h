#pragma once
#include <Game/Game.h>

/// @brief キャラクターコンポーネント
struct Character : ComponentBase<Character>
{
	inline static const float JUMP_BUFFER_THRESHOLD_SEC{ 0.03f };  ///< 着地前のジャンプ入力から許容する秒数

	constexpr Character() = default;

	void Move(
	    const Vec3 _moveVelocity)
	{
		moveVelocity = _moveVelocity;
	}

	/// @brief ジャンプ入力を受け付け、バッファタイマーをリセットする
	void Jump(
	    const float _jumpHeight)
	{
		jumpHeight         = _jumpHeight;
		jumpElapsedTimeSec = 0.0f;
	}

	/// @brief バッファを消費済みにする
	void ConsumeJumpBuffer()
	{
		jumpElapsedTimeSec = JUMP_BUFFER_THRESHOLD_SEC + 1.0f;
	}

	/// @brief バッファが有効か判定する
	bool HasJumpBuffer() const
	{
		return jumpElapsedTimeSec <= JUMP_BUFFER_THRESHOLD_SEC;
	}

	Vec3 velocityCurr{};          ///< 現在の速度
	Vec3 moveVelocity{};          ///< 移動速度
	float jumpHeight{};           ///< ジャンプで飛ぶ高さ
	float gravityPerSec{ 9.8f };  ///< 重力加速度
	float dragForcePerSec{};      ///< 空気抵抗(1秒間あたりの)
	float airborneTimeSec{};      ///< 地面から離れている秒数(0以下で着地)
	float jumpElapsedTimeSec{};   ///< ジャンプ入力があってからの秒数
};
