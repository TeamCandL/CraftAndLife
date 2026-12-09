#pragma once
#include <Game/Game.h>
#include <Game/PlayScene/ItemSystem.h>
#include <Game/PlayScene/PlayerBag.h>
#include <Game/PlayScene/Player/PlayerJobType.h>
#include <Game/UI/ImageObject.h>
#include <Game/UI/TextObject.h>
#include <nlohmann-json/json.hpp>
#include <unordered_map>
#include <span>

struct PlayerBag;

inline void from_json_UITransform(
    const nlohmann::json& _j,
    UITransform& _transform)
{
	_j.at("x").get_to(_transform.position.x);
	_j.at("y").get_to(_transform.position.y);
	_j.at("width").get_to(_transform.scale.x);
	_j.at("height").get_to(_transform.scale.y);
}

/// @brief クラフトに必要な素材のUIをまとめた構造体
struct RecipeMaterial
{
	GameObject objRecipeMaterialElementImage{};  ///< 画像
	GameObject objRecipeMaterialElementText{};   ///< 名前
	GameObject objRecipeHeldElement{};           ///< 所持数
	GameObject objRecipeRequiredElement{};       ///< 必要数
	GameObject objRecipeSlashElement{};          ///< スラッシュ
	ItemId craftItemId{ EMPTY_ITEM_ID };         ///< クラフトされるアイテムのId
};

/// @brief クラフトのUIを表示するクラスのデータ
struct CraftUIData
{
	CraftUIData(GameObject _objPlayer, const GameObject _objTextChated);

  protected:
	ItemId selectedItemId{ EMPTY_ITEM_ID };  ///< 選択中のアイテムのId
	GameObject objListBox{};                 ///< クラフトするアイテムを選ぶ用のリストボックス
	Resource<Font> font{ FontLoadConfig{}
		                     .WithFile("Font/Stick/Stick-Regular.ttf")
		                     .WithFamilyName(L"Stick")
		                     .WithFontSize(32)
		                     .WithFontAlignment(FontAlignment_Center) };

	Resource<ResourceType::Texture> backgroundTexture{ "Image/UI/craft_ui_background.png" };
	Resource<ResourceType::Texture> craftPreviewbackgroundTexture{ "Image/UI/craft_preview.png" };

	GameObject objCraftBackgroundImage{};  ///< クラフト画面の背景

	GameObject objSelectedItemImage{};       ///< 選択中のアイテムの画像
	GameObject objSelectedItemText{};        ///< 選択中のアイテムの名前
	GameObject objSelectedItemBackground{};  ///< 選択中のアイテムの背景に表示される画像

	GameObject objSelectedItemOnlyJobLabel{};  ///< 選択中のアイテムはそのジョブ専用!って表示する用のテキスト

	// レシピ画面
	GameObject objRecipeMaterialLabel{};  ///< 「素材」
	GameObject objRecipeHeldLabel{};      ///< 「所持数」
	GameObject objRecipeRequiredLabel{};  ///< 「必要数」
	GameObject objRecipeSlashLabel{};     ///< 「/」

	Vec2 materialElementImageBegin{};  ///< 要素の画像の描画開始位置

	Vec2 materialElementImageSize{};  ///< 要素の画像のサイズ

	Vec2 materialElementNameBegin{};  ///< 要素の名前の描画開始位置

	Vec2 materialElementHeldBegin{};  ///< 要素の所持数テキストの描画開始位置

	Vec2 materialElementRequiredBegin{};  ///< 要素の必要数テキストの描画開始位置

	Vec2 materialElementSlashBegin{};  ///< 要素の所持数と必要数の間に描画されるスラッシュの描画開始位置

	std::vector<ItemAllInfo> craftableItems;  ///< クラフト可能なアイテムの配列

	std::unordered_map<ItemId, std::vector<RecipeMaterial>> recipeUIMap;  ///< ItemId→レシピ

	GameObject objPlayer{};                            ///< プレイヤーのオブジェクト
	PlayerJobType playerJobType{ PlayerJobType_Max };  ///< プレイヤーのジョブ

	GameObject objChatTextLog{};  ///< テキストチャットUI
};

/// @brief クラフトのUIを表示するクラス
struct CraftUI : ObjectBase<CraftUIData>
{
	using ObjectBase<CraftUIData>::ObjectBase;
	void Start() override;
	void Update() override;
	/// @brief UIを更新する
	/// @return
	ItemId UpdateUI();
	/// @brief UIの表示/非表示を切り替える
	/// @param _isActive
	void SetActiveAll(const bool _isActive);

  private:
	void SetTextObjectFromJson(const nlohmann::json& _json, const GameObject& _obj);
	void SetImageObjectFromJson(const nlohmann::json& _json, const GameObject& _obj);
	/// @brief クラフト素材の必要数に基づいて必要素材のUIを更新
	/// @param _requirements クラフト素材の必要条件の一覧
	/// @param _recipeMaterial 更新対象となる必要素材の一覧
	void UpdateRequirementUI(
	    const std::vector<CraftMaterialRequirement>& _requirements,
	    std::vector<RecipeMaterial>& _recipeMaterial);
	/// @brief 必要素材のUIの表示/非表示を切り替える
	/// @param _recipes 必要素材のUIの配列
	/// @param _isActive trueなら表示、falseなら非表示
	void SetRecipeUIActive(std::vector<RecipeMaterial>& _recipes, const bool _isActive);
	/// @brief アイテムを追加する用のデバッグウィンドウ
	void DrawDebugItemAddWindow();
};
