#pragma once
#include <Game/Game.h>

/// @brief 昼夜サイクルを操作するオブジェクトのデータ
struct DayControllerData
{
	/// @brief 空アニメーションのキー
	struct SkyAnimKey
	{
		float timeSec{};    ///< 時刻
		Float4 skyParam{};  ///< 空の値
	};
	/// @brief 日光アニメーションのキー
	struct LightAnimKey
	{
		float timeSec{};        ///< 時刻
		Vec3 directionParam{};  ///< 日光の値
	};

	/// @brief 空の種類
	using SkyParamType = uint32_t;
	/// @brief 空の種類
	enum SkyParamType_ : SkyParamType
	{
		SkyParamType_MidNight,
		SkyParamType_MidDay,
		SkyParamType_Sunset,
		SkyParamType_Sunrise,
		SkyParamType_Max,
	};
	/// @brief 日光の種類
	using LightParamType = uint32_t;
	/// @brief 日光の種類
	enum LightParamType_ : LightParamType
	{
		LightParamType_MX,
		LightParamType_MXM,
		LightParamType_Zero,
		LightParamType_PXM,
		LightParamType_PX,
		LightParamType_Max,
	};

	/// @brief コンストラクタ
	/// @param _objSky 空のオブジェクト
	DayControllerData(
	    const GameObject _objSky) :
	    objSky{ _objSky }
	{
	}
	const std::array<Float4, SkyParamType_Max> SKY_PARAMS  ///< 空のアニメーションパラメータ
	    {
		    Float4{ 1.0f, 0.44f, 0.0f, 0.0f },
		    Float4{ 0.0f, 1.0f, 0.0f, 0.0f },
		    Float4{ 0.55f, 0.0f, 0.61f, 0.34f },
		    Float4{ 0.45f, 0.0f, 0.3f, 0.08f },
	    };

	const std::array<Vec3, LightParamType_Max> LIGHT_PARAMS  ///< 日光のアニメーションパラメータ
	    {
		    Vec3{ -2.5f, -1.0f, 0.0f },  // 東からの朝焼け
		    Vec3{ -2.1f, -1.0f, 0.0f }, Vec3{ 0.0f, -1.0f, 0.0f },
		    Vec3{ +2.1f, -1.0f, 0.0f }, Vec3{ +2.5f, -1.0f, 0.0f },  // 西からの夕焼け
	    };

	std::vector<SkyAnimKey> skyAnimKeys  ///< 空のアニメーション
	    {
		    {
		        0.0f,
		        SKY_PARAMS[SkyParamType_MidDay],
		    },
		    {
		        80.0f,
		        SKY_PARAMS[SkyParamType_MidDay],
		    },
		    {
		        85.0f,
		        SKY_PARAMS[SkyParamType_Sunset],
		    },
		    {
		        90.0f,
		        SKY_PARAMS[SkyParamType_MidNight],
		    },
		    {
		        170.0f,
		        SKY_PARAMS[SkyParamType_MidNight],
		    },
		    {
		        175.0f,
		        SKY_PARAMS[SkyParamType_Sunrise],
		    },
		    {
		        180.0f,
		        SKY_PARAMS[SkyParamType_MidDay],
		    },
	    };

	std::vector<LightAnimKey> lightAnimKeys  ///< 日光のアニメーション
	    {
		    { 0.0f, LIGHT_PARAMS[LightParamType_MXM] },    { 40.0f, LIGHT_PARAMS[LightParamType_Zero] },
		    { 80.0f, LIGHT_PARAMS[LightParamType_PXM] },   { 90.0f, LIGHT_PARAMS[LightParamType_PX] },
		    { 90.0f, LIGHT_PARAMS[LightParamType_MX] },    { 100.0f, LIGHT_PARAMS[LightParamType_MXM] },
		    { 140.0f, LIGHT_PARAMS[LightParamType_Zero] }, { 170.0f, LIGHT_PARAMS[LightParamType_PX] },
		    { 170.0f, LIGHT_PARAMS[LightParamType_MX] },   { 180.0f, LIGHT_PARAMS[LightParamType_MXM] },
	    };

	Vec3 lightDir{ 0, -1, 0 };  ///< 日光の方向

	float boost{ 1.0f };  ///< 速度

	// 朝・夜の切り替わりSE
	Resource<Audio> morningSE{ "BGM_SE/The sound of morning arriving.wav" };
	Resource<Audio> nightfallSE{ "BGM_SE/The sound of nightfall.mp3" };

	// 現在の時間帯
	bool isNight{ false };

	// 霧の設定が初期化済みか
	bool isFogInitialized{ false };

	// 霧に設定した時間帯
	bool isFogNight{ false };

	// 現在の日付（1日目から開始）
	int32_t currentDay{ 1 };

	bool isDayChanged{ true };  ///< 日付が変更されたフレームか

	float currentTimeSec{};
	GameObject objSky{};

	// 昼の環境音
	Resource<Audio> daytimeAmbientSE{ "BGM_SE/Daytime ambient sounds.mp3" };

	// 夜の環境音
	Resource<Audio> nighttimeAmbientSE{ "BGM_SE/Nighttime ambient sounds.mp3" };

	// 環境音の初期化が済んでいるか
	bool isAmbientInitialized{ false };

	// 霧の現在の設定
	float currentFogBegin{ 80.0f };
	float currentFogEnd{ 220.0f };
	Color currentFogColor{ 0.6f, 0.7f, 0.8f };

	// 霧の目標設定
	float targetFogBegin{ 80.0f };
	float targetFogEnd{ 220.0f };
	Color targetFogColor{ 0.6f, 0.7f, 0.8f };
};

/// @brief 昼夜サイクルを操作するオブジェクト
struct DayController : ObjectBase<DayControllerData>
{
	using ObjectBase<DayControllerData>::ObjectBase;

	void Update() override;

	float GetCurrentTimeSec() const
	{
		return Data().currentTimeSec;
	}

	void SetCurrentTimeSec(
	    float _timeSec)
	{
		Data().currentTimeSec = _timeSec;
	}

	int32_t GetCurrentDay() const
	{
		return Data().currentDay;
	}

	void SetCurrentDay(
	    int32_t _day)
	{
		Data().currentDay = _day;
	}

	/// @brief 現在が夜かどうかを取得
	/// @return true：夜 / false：昼
	bool IsNight() const
	{
		return Data().isNight;
	}

	/// @brief	現在のフレームで日付が変更されたかどうかを取得する
	/// @return
	bool IsDayChanged() const
	{
		return isDayChanged;
	}
};