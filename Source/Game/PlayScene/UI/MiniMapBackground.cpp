
#include "MiniMapBackground.h"

void MiniMapBackground::Start()
{
	// 円形マスクの設定
	image.minRadius     = 0.0f;
	image.maxRadius     = 87.0f;
	image.beginAngleRad = 0.0f;
	image.sizeAngleRad  = DirectX::XM_2PI;

	// UVオフセット初期化
	image.uvOffset = { 0.0f, 0.0f };

	// 背景画像のサイズ
	transform.scale = { 400.0f, 400.0f };  // 画像の横幅、高さ設定

	// 背景画像の表示位置
	transform.position = { centerPosition.x - transform.scale.x * 0.5f, centerPosition.y - transform.scale.y * 0.5f };
}

void MiniMapBackground::Update()
{
	if (objPlayer.IsEmpty())
	{
		return;
	}

	// プレイヤーのワールド座標
	Transform& playerTransform = Get<Transform>(objPlayer);
	const Vec3 playerPosition  = playerTransform.position;

	// ワールド座標をUV座標に変換
	const float halfMapSize = mapWorldSize * 0.5f;

	const float playerUV_X = (playerPosition.x + halfMapSize) / mapWorldSize;

	const float playerUV_Y = (playerPosition.z + halfMapSize) / mapWorldSize;

	// プレイヤーを円の中心に固定
	image.uvOffset = { playerUV_X - 0.5f, 0.5f - playerUV_Y };
}
