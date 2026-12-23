#pragma once
#include <Game/Game.h>

/// @brief 仮想キーボード入力モード
using VirtualKeyboardInputType = int32_t;
/// @brief 仮想キーボード入力モード
enum VirtualKeyboardInputType_ : VirtualKeyboardInputType
{
	VirtualKeyboardInputType_Qwerty,          ///< Qwerty配列
	VirtualKeyboardInputType_QwertyLower,     ///< Qwerty配列
	VirtualKeyboardInputType_Hiragana,        ///< ひらがな
	VirtualKeyboardInputType_HiraganaDouble,  ///< ひらがな濁点
	VirtualKeyboardInputType_HiraganaHalf,    ///< ひらがな半濁点
	VirtualKeyboardInputType_HiraganaLower,   ///< ひらがな小文字
	VirtualKeyboardInputType_Katakana,        ///< カタカナ
	VirtualKeyboardInputType_KatakanaDouble,  ///< カタカナ濁点
	VirtualKeyboardInputType_KatakanaHalf,    ///< カタカナ半濁点
	VirtualKeyboardInputType_KatakanaLower,   ///< カタカナ小文字
	VirtualKeyboardInputType_Max,             ///< 最大数
};

/// @brief 仮想キーボードのキーキャップのデータ
struct VirtualKeyboardData
{
	VirtualKeyboardData() {}

	std::array<Resource<Svg>, VirtualKeyboardInputType_Max> keyboardSvgs{
		"keyboard_qwerty.svg",         "keyboard_qwertylower.svg",    "keyboard_hiragana.svg",
		"keyboard_hiraganadouble.svg", "keyboard_hiraganahalf.svg",   "keyboard_hiraganalower.svg",
		"keyboard_katakana.svg",       "keyboard_katakanadouble.svg", "keyboard_katakanahalf.svg",
		"keyboard_katakanalower.svg",
	};

	VirtualKeyboardInputType inputType{};                 ///< 現在の入力タイプ
	std::vector<GameObject> objCaps{};                    ///< 表示中のキーキャップオブジェクト
	std::vector<std::vector<int32_t>> capsLinkIndices{};  ///< 各キーキャップが参照可能なオブジェクトのインデックスたち
	float thresholdCanMoveDistance{ 150.0f };

	GameObject objCursor{};  ///< キーカーソル
};

/// @brief 仮想キーボードのキーキャップ
struct VirtualKeyboard : ObjectBase<VirtualKeyboardData>
{
	using ObjectBase<VirtualKeyboardData>::ObjectBase;

	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;
	/// @brief 描画処理
	void Draw() override;

	/// @brief キーボードを変更する
	/// @param _type キーボードの種類
	void ChangeKeyboard(const VirtualKeyboardInputType _type = -1);

	/// @brief SVGからキーボードを読み込む
	/// @param _svg SVG
	void Load(const Resource<Svg>& _svg);
};
