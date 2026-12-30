#include "pch\pch.h"
#include "ReticleCircle.h"

void ReticleCircle::Start()
{
	image.maxRadius = maxRadius;
	image.minRadius = minRadius;
}

void ReticleCircle::Update()
{
	if (timeCurrentSec > timeMaxSec || timeCurrentSec < 0.0f || timeMaxSec <= 0.0f)
	{
		image.beginAngleRad = 0.0f;
		image.sizeAngleRad  = 0.0f;
		return;
	}
	image.beginAngleRad = 0.0f;
	image.sizeAngleRad  = DirectX::XM_2PI * (timeCurrentSec / timeMaxSec);

	timeCurrentSec -= Get<DeltaTime>();
}

void ReticleCircle::SetTime(
    const float _time)
{
	timeMaxSec = timeCurrentSec = _time;
	image.beginAngleRad         = 0.0f;
}
