#include "pch\pch.h"
#include "SeabirdsController.h"
#include "Seabird.h"
#include <mtbin/mtbin.h>

void SeabirdsController::Start()
{
	using namespace mtbin;
	std::ifstream file(recordingFileName, std::ios::binary | std::ios::ate);

	VCU_ASSERT(file && "録画ファイルが開けない！");

	const auto size = file.tellg();

	VCU_ASSERT(size > 0 && "録画ファイルのサイズ取得できない！");
	std::vector<char> buffer(static_cast<size_t>(size));

	file.seekg(0, std::ios::beg);

	if (!buffer.empty())
	{
		file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));

		VCU_ASSERT(file && "録画ファイルの読み取り失敗！");
	}

	BinaryReader br{ reinterpret_cast<Byte*>(buffer.data()), buffer.size() };

	uint32_t frameCount = br.Read<uint32_t>();
	recordingData.resize(frameCount);
	for (size_t i = 0; i < frameCount; i++)
	{
		recordingData[i] = SeabirdRecordData{
			.input{
			    .onFire        = br.Read<bool>(),
			    .pressedToward = br.Read<bool>(),
			    .pressedAway   = br.Read<bool>(),
			    .pressedRotation{ br.Read<float>(), br.Read<float>() },
			},
			.flightHeight     = br.Read<float>(),
			.distanceToTarget = br.Read<float>(),
		};
	}

	float distance{ 10.0f };
	float offsetHeight{ 30.0f };
	uint32_t frameDistance{ 60 * 10 };
	for (size_t line = 1; line <= 5; line++)
	{
		float offsetX{ static_cast<float>(line) * -0.5f };
		for (size_t column = 0; column < line; column++)
		{
			objSeabirds.push_back(GetScene().Instantiate<Seabird>(
			    Vec3{ offsetX + distance * static_cast<float>(column),
			          offsetHeight,
			          distance * static_cast<float>(line) },
			    static_cast<uint32_t>(frameDistance * (line + column))));
			Get<Seabird>(objSeabirds.back()).SetTarget(objTarget);
		}
	}
}

void SeabirdsController::Update()
{
	for (const auto& obj : objSeabirds)
	{
		Seabird& seabird = Get<Seabird>(obj);

		uint32_t frame = (seabird.Data().frame + 1) % recordingData.size();

		if (recordingData[frame].input.pressedToward)
		{
			uint32_t increment{};
			// ターゲットに近づきすぎているならスキップする
			while (seabird.Data().distanceToTarget < recordingData[frame].distanceToTarget)
			{
				increment++;
				frame = (frame + 1) % recordingData.size();
				if (increment >= recordingData.size())
				{
					break;
				}
			}
		}

		seabird.Data().frame = frame;

		seabird.UpdateInput(recordingData[frame].input);

		if (seabird.Data().flightHeight <= minGroundClearance)
		{
			seabird.UpMove();
		}
	}
}
