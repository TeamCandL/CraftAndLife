#pragma once
#include <Game/Game.h>

/// @brief 海鳥プレイヤーのデータ
struct SeabirdPlayerData
{
	SeabirdPlayerData(
	    const GameObject _objNPC) :
	    objNPC{ _objNPC }
	{
	}

	GameObject objNPC{};       ///< 攻撃対象オブジェクト
	GameObject objRecorder{};  ///< 録画用レコーダーオブジェクト
	GameObject objTarget{};    ///< 操作対象
};

/// @brief 海鳥プレイヤー
struct SeabirdPlayer : ObjectBase<SeabirdPlayerData>
{
	using ObjectBase<SeabirdPlayerData>::ObjectBase;

	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;
};
