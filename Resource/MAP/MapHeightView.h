#pragma once

#include <cstdint>

struct MAP;

class MapHeightView
{
  public:
	// 高さマップをBMP形式で保存
	static bool Save(MAP& map, const char* fileName);

  private:
	// 高さに応じた色を取得
	static void GetHeightColor(
	    float height,
	    float minHeight,
	    float maxHeight,
	    uint8_t& red,
	    uint8_t& green,
	    uint8_t& blue);
};