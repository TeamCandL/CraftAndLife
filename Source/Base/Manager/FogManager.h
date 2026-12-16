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

		/// @brief 霧の有効・無効を切り替える
		void SetEnabled(bool _enabled);

	  private:
		Resource<Material> fogMaterial_{};
		Resource<Material> noFogMaterial_{};

		Dx11Manager& dx11Manager_;

		bool isEnabled_{ true };
	};
}  // namespace cha