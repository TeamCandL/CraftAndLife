#pragma once
#include <Game/Game.h>

/// @brief Characterコンポーネントを更新するシステムのデータ
struct CharacterSystemData
{
	inline static const float GROUND_SNAP_EPSILON{ 0.02f };
};

/// @brief Characterコンポーネントを更新するシステム
struct CharacterSystem : SystemObjectBase<CharacterSystem, CharacterSystemData>
{
	/// @brief 更新処理
	void Update() override;
};
