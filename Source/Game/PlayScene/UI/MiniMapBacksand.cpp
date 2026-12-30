#include "MiniMapBacksand.h"

void MiniMapBacksand::Start()
{
	image.minRadius = 0.0f;
	image.maxRadius = 87.0f;

	image.beginAngleRad = 0.0f;
	image.sizeAngleRad  = DirectX::XM_2PI;

	image.uvOffset = { 0.0f, 0.0f };

	// マップ全体を大きく描画
	transform.scale = { 2000.0f, 2000.0f };

	// ミニマップの中心に配置
	transform.position = { centerPosition.x - transform.scale.x * 0.5f, centerPosition.y - transform.scale.y * 0.5f };
}
void MiniMapBacksand::Update()
{
	// 背景を固定する
	image.uvOffset = { 0.0f, 0.0f };
}