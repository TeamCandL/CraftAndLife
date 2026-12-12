#include "pch\pch.h"
#include "SeabirdRecorder.h"
#include <Game/PlayScene/Seabirds/Seabird.h>
#include <mtbin/mtbin.h>
#include <imgui/imgui_stdlib.h>

void SeabirdRecorder::Update()
{
	ImGui::Begin("SeabirdRecorder");
	if (ImGui::Button(recording ? "録画終了" : "録画開始"))
	{
		if (recording)
		{
			StopRecording();
		}
		else
		{
			StartRecording();
		}
	}

	if (recording)
	{
		ImGui::BeginDisabled();
	}

	ImGui::Text("録画バッファーフレーム数%d", recordBuffer.size());
	ImGui::InputText("ファイル名", &name);
	if (ImGui::Button("録画データを出力する"))
	{
		SaveRecordingToFile(name);
	}

	if (recording)
	{
		ImGui::EndDisabled();
	}

	ImGui::End();
}

void SeabirdRecorder::UpdateInput(
    const SeabirdInputData& _data)
{
	Seabird& seabird = Get<Seabird>(objTargetSeabird);
	seabird.UpdateInput(_data);

	if (!recording)
	{
		return;  // 収録外は無視
	}

	// 録画データ追記
	recordBuffer.push_back({ _data, seabird.Data().flightHeight, seabird.Data().distanceToTarget });
}

void SeabirdRecorder::StartRecording()
{
	recordBuffer.clear();
	recording = true;
}

void SeabirdRecorder::StopRecording()
{
	recording = false;
}

bool SeabirdRecorder::SaveRecordingToFile(
    const fs::path _fileName)
{
	using namespace mtbin;

	std::vector<Byte> data(19 * recordBuffer.size() + sizeof(uint32_t));
	BinaryWriter bw{ data.data(), data.size() };

	bw.Write(static_cast<uint32_t>(recordBuffer.size()));
	for (const auto& record : recordBuffer)
	{
		bw.Write(record.input.onFire);
		bw.Write(record.input.pressedToward);
		bw.Write(record.input.pressedAway);
		bw.Write(record.input.pressedRotation.x);
		bw.Write(record.input.pressedRotation.y);
		bw.Write(record.flightHeight);
		bw.Write(record.distanceToTarget);
	}

	std::ofstream ofs{ _fileName, std::ios::binary };

	if (!ofs)
	{
		return false;
	}

	if (!data.empty())
	{
		ofs.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
	}

	// 書き込み中にエラーが起きていないか確認する
	return static_cast<bool>(ofs);
}
