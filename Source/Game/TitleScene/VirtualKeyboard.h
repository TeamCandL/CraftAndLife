#pragma once
#include <Game/Game.h>

/// @brief 仮想キーボード入力モード
using VirtualKeyboardInputType = int32_t;
/// @brief 仮想キーボード入力モード
enum VirtualKeyboardInputType_ : VirtualKeyboardInputType
{
	VirtualKeyboardInputType_Qwerty,    ///< Qwerty配列
	VirtualKeyboardInputType_Hiragana,  ///< ひらがな
	VirtualKeyboardInputType_Katakana,  ///< カタカナ
	VirtualKeyboardInputType_Max,       ///< 最大数
};

/// @brief 仮想キーボードのキーキャップのデータ
struct VirtualKeyboardData
{
	std::array<Resource<Svg>, VirtualKeyboardInputType_Max> keyboardSvgs{
		"keyboard_qwerty.svg",
		"keyboard_hiragana.svg",
		"keyboard_katakana.svg",
	};

	VirtualKeyboardInputType inputType{};  ///< 現在の入力タイプ
	std::vector<GameObject> objCaps{};     ///< 表示中のキーキャップオブジェクト
};

/// @brief 仮想キーボードのキーキャップ
struct VirtualKeyboard : ObjectBase<VirtualKeyboardData>
{
	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;

	/// @brief キーボードを変更する
	/// @param _type キーボードの種類
	void ChangeKeyboard(const VirtualKeyboardInputType _type = -1);

	/// @brief SVGからキーボードを読み込む
	/// @param _svg SVG
	void Load(const Resource<Svg>& _svg);
};
