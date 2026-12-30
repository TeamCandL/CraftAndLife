#pragma once
#include <Game/Game.h>
#include <Game/PlayScene/Seabirds/SeabirdRecordData.h>

/// @brief 海鳥レコーダーのデータ
struct SeabirdRecorderData
{
	GameObject objTargetSeabird{};  ///< レコード対象の海鳥オブジェクト
	bool recording{ false };        ///< 録画中か true / false

	std::vector<SeabirdRecordData> recordBuffer{};  ///< 録画バッファー

	std::string name{ "SeabirdRec.dat" };
};

/// @brief 海鳥レコーダー
struct SeabirdRecorder : ObjectBase<SeabirdRecorderData>
{
	/// @brief 更新処理
	void Update();

	/// @brief 録画対象をセットする
	/// @param _objTargetSeabird 録画対象にする海鳥オブジェクト
	void SetTarget(
	    const GameObject _objTargetSeabird)
	{
		objTargetSeabird = _objTargetSeabird;
	}

	/// @brief 入力更新する
	/// @param _data 入力データ
	void UpdateInput(const SeabirdInputData& _data);

	/// @brief 録画開始
	void StartRecording();
	/// @brief 録画終了
	void StopRecording();
	/// @brief 録画ファイルを出力する
	/// @param _fileName ファイル名
	bool SaveRecordingToFile(const fs::path _fileName);
};
