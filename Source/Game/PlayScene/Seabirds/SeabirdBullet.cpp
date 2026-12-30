#include "pch\pch.h"
#include "SeabirdBullet.h"
#include <Game/System/GroundSystem.h>

void SeabirdBullet::Update()
{
	velocity.y -= gravity * Get<DeltaTime>();

	transform.position += velocity * Get<DeltaTime>();

	ITerrain& terrain         = Get<GroundSystem>();
	const float GROUND_HEIGHT = terrain.GetHeight(transform.position.x, transform.position.z);
	if (transform.position.y < GROUND_HEIGHT)
	{
		DestroyMe();
	}
}

void SeabirdBullet::Draw()
{
	Get<Dx11Manager>().SetShader(shader);
	Get<Dx11Manager>().SetMaterial(transform.GetMaterial());

	const auto& subParts{ model.Get().subParts };
	for (const auto& parts : subParts)
	{
		Get<Dx11Manager>().SetSurface(parts.mesh);
		Get<Dx11Manager>().SetMaterial(parts.material);
		Get<Dx11Manager>().SetMaterial(parts.transformMaterial);
		Get<Dx11Manager>().Draw();
	}
}
