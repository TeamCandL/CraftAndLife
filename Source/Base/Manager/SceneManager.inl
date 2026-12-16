#include "SceneManager.h"

namespace cha
{
	template <typename SceneT> inline SceneT& SceneManager::GetCurrentSceneCasted()
	{
		return *static_cast<SceneT*>(pCurrentScene_.get());
	}
}  // namespace cha
