#pragma once
#include <Game/Game.h>
#include <DirectXMath.h>
#include <Game/Component/UI/UIWorldBinder.h>

/// @brief ゲスト用の敵のHPバーのデータ
struct OtherEnemyHpBarData
{
	OtherEnemyHpBarData() = default;
	OtherEnemyHpBarData(
	    const Vec3& initialPos)
	{
	}
	OtherEnemyHpBarData(
	    GameObject _enemy,
	    const Vec3& _initialPos,
	    int32_t _hp,
	    int32_t _maxHp) :
	    ownerEnemy(_enemy),
	    hp(_hp),
	    maxHp(_maxHp),
	    m_worldPosition(_initialPos)
	{
		if (maxHp > 0)
		{
			hpRatio = static_cast<float>(hp) / static_cast<float>(maxHp);
		}

		targetHpRatio = hpRatio;
	}

	const int32_t BAR_WIDTH{ 200 };  // ゲージの最大幅
	const int32_t BAR_HEIGHT{ 30 };  // ゲージの高さ
	// --- 減るゲージ（バー）用（手前・レイヤー10000） ---
	Resource<Texture> barTexture{ "Image/UI/EnemyHpBar.png" };
	Component<UITransform> barTransform{ Vec2{ -BAR_WIDTH / 2, -BAR_HEIGHT / 2 },
		                                 Vec2{ BAR_WIDTH, BAR_HEIGHT },
		                                 UILayerOrder{ 2 }.WithUser(10000) };
	Component<UIImage> barImage{ barTexture };
	Component<Transform> transform{};
	Component<UIWorldBinder> uiWorldBinder{ barTransform, transform, 0.0f };

	GameObject ownerEnemy;
	GameObject objBackGround;
	int32_t hp{};
	int32_t maxHp{ 100 };
	float hpRatio{ 1.0f };  // HPの割合（0.0f〜1.0f）
	float targetHpRatio{ 1.0f };

	Vec3 m_worldPosition{ 0.0f, 0.0f, 0.0f };
	Vec3 m_offset{ 0.0f, 2.2f, 0.0f };  // 頭上の高さ
};

/// @brief ゲスト用の敵のHPバー
struct OtherEnemyHpBar : ObjectBase<OtherEnemyHpBarData>
{
	using ObjectBase<OtherEnemyHpBarData>::ObjectBase;

	void Start() override;
	void Update() override;

	void SetTargetPosition(const Vec3& _position);
	void SetHp(const int32_t _hp);
};
