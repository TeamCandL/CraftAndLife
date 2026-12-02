#pragma once
#include <Game/Game.h>

/// @brief 霧マネージャー
class FogManager : IManager
{
  public:
	/// @brief 更新処理
	void Update();

	/// @brief 解放処理
	void Release() override;

  private:
	Resource<Material> fogMaterial{};
};
