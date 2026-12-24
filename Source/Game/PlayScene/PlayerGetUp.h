#pragma once
#include <Game/Game.h>

struct PlayerData;

enum class GetUpPhase
{
	None,            ///< 演出開始前
	UpperBodyRaise,  ///< 上半身を起こす工程
	LookAround,      ///< 首を左右に振る工程
	StandUp,         ///< 立ち上がる工程
	Complete         ///< 演出完了
};

/// @brief プレイヤーが起き上がるデータ
struct PlayerGetUpData
{
	PlayerGetUpData(
	    const GameObject _objPlayer) :
	    transform{ _objPlayer }
	{
	}

	Resource<Shader> shader{ "Shader/Unlit.hlsl" };
	Resource<Shader> shadowShader{ "Shader/ShadowMap.hlsl" };

	Component<Transform> transform{};
	// Component<TransformAnimator> transformAnimator{};

	static constexpr float HEAD_START_TIME = 0.3f;  ///< 頭を動かす工程の開始時間
	static constexpr float HEAD_ANIM_SPEED = 0.5f;  ///< 頭を動かす工程のアニメーション速度

	float headElapsedTime{ 0.0f };  ///< 頭を動かす工程の経過時間
	float startAnimTime{ 0.0f };    ///< アニメーションの開始時間

	int LookAroundAnimCount{ 0 };  ///< 周囲を見回す工程のアニメーション回数

	bool isAnimPreviewingDebug{ false };

	bool isGetUpPlaying{ false };  ///< 起き上がりの条件を満たしたか
	bool isAnimation{ false };     ///< アニメーション中か
	bool isGetUp{ false };         ///< 起き上がったか

	bool isHeadAnimation{ false };  ///< 頭を縦に動かす工程のアニメーション中か
	bool isSetAnimTime{ false };    ///< アニメーションの時間を設定したか

	bool lookLeft{ false };     ///< 周囲を見回す工程で左を向くか
	bool lookRight{ false };    ///< 周囲を見回す工程で右を向くか
	bool reverseAnim{ false };  ///< 周囲を見回す工程で逆アニメーション中か否か

	bool isStandUpAnimStarted{ false };   ///< 立ち上がる工程のアニメーションが開始されたか
	bool isStandUpAnimFinished{ false };  ///< 立ち上がる工程のアニメーションが終了したか
	bool isStandUpStarted{ false };       ///< 立ち上がる工程が開始されたか

	GetUpPhase phase{ 0 };
};

/// @brief プレイヤーが起き上がる処理
struct PlayerGetUp : ObjectBase<PlayerGetUpData>
{
	using ObjectBase<PlayerGetUpData>::ObjectBase;

	/// @brief 更新処理
	void Start() override;

	/// @brief 更新処理
	/// @param _playerData プレイヤーのデータ
	void Update(PlayerData& _playerData);

	/// @brief 描画処理
	void Draw() override;

	/// @brief 影マップ描画処理
	void DrawShadowMap() override;

	void RegisterAnimation(PlayerData& _playerData);

	bool IsGetUp() const
	{
		return isGetUp;
	}

	bool IsSetAnimTime() const
	{
		return isSetAnimTime;
	}

	float GetStartAnimTime() const
	{
		return startAnimTime;
	}

	void ResetSetAnimTime()
	{
		isSetAnimTime = false;
	}

	/// @brief 起き上がるまでのアニメーションを順に制御する処理
	void GetUpAnimation(PlayerData& _playerData);

	/// @brief プレイヤーを横たわった姿勢にする
	void SetLyingPose(PlayerData& _playerData);

	/// @brief 頭を動かすアニメーションの実行
	void UpdateTurnHead(PlayerData& _playerData);

	/// @brief 上半身を起こすアニメーションの実行
	void UpdateUpperBodyRaise(PlayerData& _playerData);

	/// @brief 周囲を見回すアニメーションの実行
	void UpdateLookAround(PlayerData& _playerData);

	/// @brief 立ち上がるアニメーションの実行
	void UpdateStandUp(PlayerData& _playerData);

	/// @brief 立ち上がるアニメーションタイプの制御
	void UpdateStandUpAnimType(PlayerData& _playerData);

	/// @brief 立ち上がり時のトランスフォーム制御
	void UpdateStandUpTransform(PlayerData& _playerData);
};
