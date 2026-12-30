
#include "pch/pch.h"
#include "MapHeightView.h"
#include "MAP.h"

#include <fstream>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <iostream>
#include <cmath>

// ============================================================
// 高さに応じた色を設定
// 低地ほど濃く、高地ほど明るくする
// ============================================================
void MapHeightView::GetHeightColor(
    float height,
    float minHeight,
    float maxHeight,
    uint8_t& red,
    uint8_t& green,
    uint8_t& blue)
{
	const float heightRange = maxHeight - minHeight;

	if (heightRange <= 0.001f)
	{
		red   = 60;
		green = 80;
		blue  = 55;
		return;
	}

	float rate = (height - minHeight) / heightRange;

	if (rate < 0.0f)
		rate = 0.0f;
	if (rate > 1.0f)
		rate = 1.0f;

	// 標高に応じた色の段階
	struct Color
	{
		float rate;
		uint8_t red;
		uint8_t green;
		uint8_t blue;
	};

	const Color colors[] = {
		{ 0.00f, 25, 55, 35 },    // 最低地：濃い緑
		{ 0.20f, 35, 85, 45 },    // 低地：深緑
		{ 0.40f, 65, 125, 55 },   // 平地：緑
		{ 0.60f, 120, 155, 65 },  // 丘：黄緑
		{ 0.80f, 175, 165, 95 },  // 高地：黄土色
		{ 1.00f, 205, 185, 145 }  // 山頂：薄茶色
	};

	const int colorCount = sizeof(colors) / sizeof(colors[0]);

	for (int i = 0; i < colorCount - 1; i++)
	{
		if (rate <= colors[i + 1].rate)
		{
			const float range = colors[i + 1].rate - colors[i].rate;

			float blend = (rate - colors[i].rate) / range;

			if (blend < 0.0f)
				blend = 0.0f;
			if (blend > 1.0f)
				blend = 1.0f;

			red = static_cast<uint8_t>(colors[i].red + (colors[i + 1].red - colors[i].red) * blend);

			green = static_cast<uint8_t>(colors[i].green + (colors[i + 1].green - colors[i].green) * blend);

			blue = static_cast<uint8_t>(colors[i].blue + (colors[i + 1].blue - colors[i].blue) * blend);

			return;
		}
	}

	red   = colors[colorCount - 1].red;
	green = colors[colorCount - 1].green;
	blue  = colors[colorCount - 1].blue;
}

// ============================================================
// 高さマップをBMP形式で保存
// ============================================================
bool MapHeightView::Save(
    MAP& map,
    const char* fileName)
{
	const int IMAGE_WIDTH  = MapConfig::MAP_WIDTH;
	const int IMAGE_HEIGHT = MapConfig::MAP_DEPTH;

	const float TILE_SIZE = MapConfig::TILE_SIZE;

	// 等高線の間隔
	const float CONTOUR_INTERVAL = 2.0f;

	// 高さデータ
	std::vector<float> heights;
	heights.resize(IMAGE_WIDTH * IMAGE_HEIGHT);

	float minHeight = 999999.0f;
	float maxHeight = -999999.0f;

	const float halfWidth = IMAGE_WIDTH * TILE_SIZE * 0.5f;
	const float halfDepth = IMAGE_HEIGHT * TILE_SIZE * 0.5f;

	// --------------------------------------------------------
	// 1. 全地点の高さを取得
	// --------------------------------------------------------
	for (int z = 0; z < IMAGE_HEIGHT; z++)
	{
		for (int x = 0; x < IMAGE_WIDTH; x++)
		{
			const float worldX = -halfWidth + (x + 0.5f) * TILE_SIZE;

			const float worldZ = -halfDepth + (z + 0.5f) * TILE_SIZE;

			const float height = map.GetHeight(worldX, worldZ);

			const int index = z * IMAGE_WIDTH + x;

			heights[index] = height;

			minHeight = (std::min)(minHeight, height);
			maxHeight = (std::max)(maxHeight, height);
		}
	}

	// 高さの確認
	std::cout << "==============================" << std::endl;
	std::cout << "地形の高さ情報" << std::endl;
	std::cout << "最低高度 : " << minHeight << std::endl;
	std::cout << "最高高度 : " << maxHeight << std::endl;
	std::cout << "高度差   : " << maxHeight - minHeight << std::endl;
	std::cout << "等高線間隔 : " << CONTOUR_INTERVAL << std::endl;
	std::cout << "==============================" << std::endl;

	// --------------------------------------------------------
	// 2. BMP画像のサイズを計算
	// --------------------------------------------------------
	const int BYTES_PER_PIXEL = 3;

	const int rowSize = (IMAGE_WIDTH * BYTES_PER_PIXEL + 3) & ~3;

	const int imageSize = rowSize * IMAGE_HEIGHT;

	const int fileSize = 14 + 40 + imageSize;

	// --------------------------------------------------------
	// 3. ファイルを開く
	// --------------------------------------------------------
	std::ofstream file(fileName, std::ios::binary);

	if (!file.is_open())
	{
		std::cout << "高さマップの保存に失敗しました。" << std::endl;
		return false;
	}

	// --------------------------------------------------------
	// 4. BMPファイルヘッダー
	// --------------------------------------------------------
	const char signature[2] = { 'B', 'M' };

	file.write(signature, 2);

	const uint32_t bmpFileSize = static_cast<uint32_t>(fileSize);

	const uint16_t reserved1 = 0;
	const uint16_t reserved2 = 0;

	const uint32_t pixelDataOffset = 54;

	file.write(reinterpret_cast<const char*>(&bmpFileSize), sizeof(bmpFileSize));
	file.write(reinterpret_cast<const char*>(&reserved1), sizeof(reserved1));
	file.write(reinterpret_cast<const char*>(&reserved2), sizeof(reserved2));
	file.write(reinterpret_cast<const char*>(&pixelDataOffset), sizeof(pixelDataOffset));

	// --------------------------------------------------------
	// 5. BMP情報ヘッダー
	// --------------------------------------------------------
	const uint32_t headerSize = 40;

	const int32_t imageWidth  = IMAGE_WIDTH;
	const int32_t imageHeight = IMAGE_HEIGHT;

	const uint16_t planes       = 1;
	const uint16_t bitsPerPixel = 24;

	const uint32_t compression  = 0;
	const uint32_t bmpImageSize = static_cast<uint32_t>(imageSize);

	const int32_t horizontalResolution = 2835;
	const int32_t verticalResolution   = 2835;

	const uint32_t colorsUsed      = 0;
	const uint32_t importantColors = 0;

	file.write(reinterpret_cast<const char*>(&headerSize), sizeof(headerSize));
	file.write(reinterpret_cast<const char*>(&imageWidth), sizeof(imageWidth));
	file.write(reinterpret_cast<const char*>(&imageHeight), sizeof(imageHeight));
	file.write(reinterpret_cast<const char*>(&planes), sizeof(planes));
	file.write(reinterpret_cast<const char*>(&bitsPerPixel), sizeof(bitsPerPixel));
	file.write(reinterpret_cast<const char*>(&compression), sizeof(compression));
	file.write(reinterpret_cast<const char*>(&bmpImageSize), sizeof(bmpImageSize));
	file.write(reinterpret_cast<const char*>(&horizontalResolution), sizeof(horizontalResolution));
	file.write(reinterpret_cast<const char*>(&verticalResolution), sizeof(verticalResolution));
	file.write(reinterpret_cast<const char*>(&colorsUsed), sizeof(colorsUsed));
	file.write(reinterpret_cast<const char*>(&importantColors), sizeof(importantColors));

	// --------------------------------------------------------
	// 6. 高さを色に変換して書き込む
	// --------------------------------------------------------
	const int paddingSize = rowSize - IMAGE_WIDTH * BYTES_PER_PIXEL;

	for (int z = IMAGE_HEIGHT - 1; z >= 0; z--)
	{
		for (int x = 0; x < IMAGE_WIDTH; x++)
		{
			const int index = z * IMAGE_WIDTH + x;

			const float height = heights[index];

			uint8_t red   = 0;
			uint8_t green = 0;
			uint8_t blue  = 0;

			// 標高カラー
			GetHeightColor(height, minHeight, maxHeight, red, green, blue);

			// ------------------------------------------------
			// 等高線の判定
			// ------------------------------------------------
			const int currentLevel = static_cast<int>(std::floor(height / CONTOUR_INTERVAL));

			bool isContour     = false;
			bool isMainContour = false;

			// 右隣の高さを確認
			if (x + 1 < IMAGE_WIDTH)
			{
				const float nextHeight = heights[index + 1];

				const int nextLevel = static_cast<int>(std::floor(nextHeight / CONTOUR_INTERVAL));

				if (currentLevel != nextLevel)
				{
					const int contourLevel = (std::max)(currentLevel, nextLevel) * static_cast<int>(CONTOUR_INTERVAL);

					isContour = true;

					if (contourLevel % 4 == 0)
					{
						isMainContour = true;
					}
				}
			}

			// 下隣の高さを確認
			if (z + 1 < IMAGE_HEIGHT)
			{
				const float nextHeight = heights[index + IMAGE_WIDTH];

				const int nextLevel = static_cast<int>(std::floor(nextHeight / CONTOUR_INTERVAL));

				if (currentLevel != nextLevel)
				{
					const int contourLevel = (std::max)(currentLevel, nextLevel) * static_cast<int>(CONTOUR_INTERVAL);

					isContour = true;

					if (contourLevel % 4 == 0)
					{
						isMainContour = true;
					}
				}
			}

			// ------------------------------------------------
			// 等高線を重ねる
			// ------------------------------------------------
			if (isMainContour)
			{
				// 4mごとの主等高線
				red   = 35;
				green = 45;
				blue  = 30;
			}
			else if (isContour)
			{
				// 2mごとの等高線
				red   = static_cast<uint8_t>(red * 0.45f);
				green = static_cast<uint8_t>(green * 0.45f);
				blue  = static_cast<uint8_t>(blue * 0.45f);
			}

			// BMPはBGR順
			file.put(static_cast<char>(blue));
			file.put(static_cast<char>(green));
			file.put(static_cast<char>(red));
		}

		// 行の余白
		for (int i = 0; i < paddingSize; i++)
		{
			file.put(0);
		}
	}

	file.close();

	if (file.fail())
	{
		std::cout << "高さマップの保存に失敗しました。" << std::endl;
		return false;
	}

	std::cout << "高さマップを保存しました: " << fileName << std::endl;

	return true;
}
