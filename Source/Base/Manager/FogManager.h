#pragma once
#include <Game/Game.h>

namespace cha
{
	class Dx11Manager;

	/// @brief 霧マネージャー
	class FogManager : public IManager
	{
	  public:
		FogManager(Dx11Manager& _dx11Manager);

		/// @brief 更新処理
		void Update();

		/// @brief 解放処理
		void Release() override;

	  private:
		Resource<Material> fogMaterial_{};
		Dx11Manager& dx11Manager_;
	};
}  // namespace cha
