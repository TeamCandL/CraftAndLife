#pragma once

#include <Game/Game.h>
namespace UI
{
	/// @brief 選択項目を指す矢印のデータ
	struct SelectedElementCursorData
	{
		Resource<ResourceType::Texture> texture{ "Image/UI/selected_recipe_cursor.png" };
		Component<UITransform> transform{};
		Component<UIImage> image{ texture };
	};
	/// @brief 選択項目を指す矢印
	struct SelectedElementCursor : ObjectBase<SelectedElementCursorData>
	{
		using ObjectBase<SelectedElementCursorData>::ObjectBase;
	};
	/// @brief リストボックスの要素のデータ
	struct ListElementData
	{
		ListElementData(
		    const std::string_view _normal,
		    const std::string_view _hover,
		    const std::string_view _label,
		    const std::string_view _value,
		    const Vec2 _begin,
		    const Vec2 _scale,
		    Resource<ResourceType::Font> _font = {},
		    const Color _color                 = Color::BLACK) :
		    textureNormal{ _normal },
		    textureHover{ _hover },
		    transform{ _begin, _scale },
		    sprite{ _normal },
		    text{ _font, _color, _label },
		    value{ _value }
		{
			transform.layerOrder = 3;
		}

		Resource<ResourceType::Font> font{};              // 文字フォント
		Resource<ResourceType::Texture> textureNormal{};  // 普通
		Resource<ResourceType::Texture> textureHover{};   // カーソルが当たってる

		Component<UITransform> transform{};   // UI座標系
		Component<UIImage> sprite{};          // UI画像
		Component<UIRaycastTarget> target{};  // 当たり判定用
		Component<UIText> text{};             // テキスト

		std::string content{};  // 表示内容
		std::string value{};    // 内部に持たせる文字列
	};
	/// @brief リストボックスの要素
	struct ListElement : ObjectBase<ListElementData>
	{
		using ObjectBase<ListElementData>::ObjectBase;
		void Update(bool _selected);
	};
	/// @brief リストボックスUIオブジェクトのデータ
	struct ListBoxData
	{
		// リストボックスの背景画像用のコンポーネント
		Component<UITransform> transform{};  // UI座標系
		Component<UIImage> sprite{};         // UI画像

		// スロット移動時のSE
		Resource<Audio> moveSE{};

	  protected:
		std::vector<GameObject> elements;
		int currentIndex{};
		GameObject selectedElementCursor{};
	};
	/// @brief リストボックスUIオブジェクト
	struct ListBox : ObjectBase<ListBoxData>
	{
		void Start() override;
		void Update() override;
		/// @brief 選択中のデータを返す
		/// @return 選択中のデータ(文字列)
		std::string GetSelectionData();
		/// @brief 要素が押されているか
		/// @return 押されている場合、true
		bool IsPushed();
		/// @brief 要素を追加する
		/// @param _element 追加する要素
		void PushBackElement(const ListElement& _element);
		/// @brief すべての要素を有効、または無効にする
		/// @param _isActive true: 有効 、false: 無効
		void SetActiveAll(const bool _isActive);

	  private:
		void MoveFocus(int _dir);
		void UpdateFocusForMouseCursor();
	};
}  // namespace UI