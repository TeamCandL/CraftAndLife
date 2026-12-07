#include "pch\pch.h"
#include "FogManager.h"

void FogManager::Update()
{
	Dx11Manager& dx11Manager = ManagerRegistry::Ref<Dx11Manager>();
	dx11Manager.SetMaterial(fogMaterial);
}

void FogManager::Release() {}
