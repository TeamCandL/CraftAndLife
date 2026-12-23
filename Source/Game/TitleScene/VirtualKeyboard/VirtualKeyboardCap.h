#pragma once
#include <Game/Game.h>

/// @brief キーボードキャップUIのデータ
struct VirtualKeyboardCapData
{
	VirtualKeyboardCapData(
	    const Vec2 _position,
	    const Vec2 _size,
	    const std::string& _text) :
	    transform{ _position, _size }
	{
		text = _text;
	}
	Resource<Texture> texture{};                                 ///< テクスチャ
	Component<UITransform> transform{};                          ///< 座標系
	Component<UIRaycastTarget> target{};                         ///< 座標系
	Component<UIImage> image{ "Image/UI/Keyboard/keycap.png" };  ///< 画像
	GameObject objText{};                                        ///< テキストオブジェクト

	std::string text{};
};

/// @brief キーボードキャップUI
struct VirtualKeyboardCap : ObjectBase<VirtualKeyboardCapData>
{
	using ObjectBase<VirtualKeyboardCapData>::ObjectBase;

	/// @brief 開始処理
	void Start() override;
	/// @brief 削除処理
	void OnDestroy() override;
};
