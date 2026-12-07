#include "pch\pch.h"
#include "OtherPlayerIcon.h"

void OtherPlayerIcon::Start() {}

void OtherPlayerIcon::Update() {}

// ミニマップ上のアイコンの位置を設定する
void OtherPlayerIcon::SetPosition(
    const float _angle,
    const float _radius)
{
	if (!isActivePlayer)
	{
		return;  // 非アクティブなら無視ざます
	}

	transform.position.x = std::cosf(_angle) * _radius + miniMapCenterPosition.x - (transform.scale.x * 0.5f);

	transform.position.y = std::sinf(_angle) * _radius + miniMapCenterPosition.y - (transform.scale.y * 0.5f);
}