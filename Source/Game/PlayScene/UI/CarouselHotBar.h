#pragma once
#include <Game/Game.h>
#include <bitset>
#include <Game/PlayScene/ItemSystem.h>
// #include <Game/UI/ImageObject.h>
#include <Game/UI/ImageRectClipObject.h>
#include <Game/UI/TextObject.h>

struct Rect
{
	Vec2 begin{};
	Vec2 size{};
};

struct SlotItemData
{
	Component<UITransform> transform{};
	Component<UIImageRectClip> image{};
	GameObject objItemCount{};
};

struct SlotItem : ObjectBase<SlotItemData>
{
	using ObjectBase<SlotItemData>::ObjectBase;
	void Reset();
	void CalculateUIWorld(const Vec3& rotate);
};

struct SlotData
{
	SlotData(
	    const Resource<Texture> _textureResource) :
	    image{ _textureResource }
	{
	}

	Component<UITransform> transform{};
	Component<UIImageRectClip> image{};
	GameObject slotItem{};
	bool selected{ false };
	bool unusable{ false };
	std::bitset<ItemType::ItemTypeMax> flag{};
};
struct Slot : ObjectBase<SlotData>
{
	using ObjectBase<SlotData>::ObjectBase;
	void CalculateUIWorld(const Vec3& rotate);
	void SetActiveObject(bool _isActive);
	void SetOrderLayer(int _order);
	TextObject& GetTextObject();
};
struct ItemLane
{
	std::vector<ItemStack> lane{};
	int idx{ 0 };
	ItemId GetSelectedItemId();
};
enum LaneType
{
	USABLE,
	MATERIAL
};
struct CarouselHotBarData
{
	CarouselHotBarData(GameObject _playerBag);
	Resource<Texture> slotTexture{ "Image/UI/slot_empty.png" };
	///< デバッグ用: スロットの判別用。普段はどのスロットも同じ画像なので判別付かないが、別の画像にすれば判別可能
	/// ------------------------------------
	Resource<Texture> slotTexture2{ "Image/UI/slot_empty_unusable.png" };
	Resource<Texture> slotTexture3{ "Image/UI/slot_selected.png" };
	Resource<Texture> slotTexture4{ "Image/UI/mini_map.png" };
	/// -----------------------------------

	// ホットスロット移動音
	Resource<Audio> moveHotbarSlotSE{ "BGM_SE/Move Hotbar Slot.mp3" };
	std::function<void()> onChangeSelectedItem{ nullptr };
	GameObject leftSlot{};
	GameObject rightSlot{};
	GameObject centerSlot{};

	GameObject leftArrow{};
	GameObject rightArrow{};
	GameObject centerSlotButton{};
	GameObject leftSlotButton{};
	GameObject rightSlotButton{};

	GameObject laneChangeButton{};
	GameObject laneChangeSquare{};
	GameObject laneChangeArrow{};

	GameObject itemThrowButton{};
	GameObject itemThrowIcon{};

	GameObject playerBag{};
	ItemLane usableLane;
	ItemLane materialLane;
	LaneType currentLane{ USABLE };

	Vec2 rectClipBegin{};
	Vec2 rectClipEnd{};

	/// @brief アニメーションに使うスロット
	GameObject tmp4thSlot{};

	struct SlotLayout
	{
		Rect slot{};
		Rect item{};
		Rect stackCount{};
		int stackCountFontSize{};
	};
	float rotateSpeedDeg{ 0.1f };

	SlotLayout leftSlotLayout{};
	SlotLayout rightSlotLayout{};
	SlotLayout centerSlotLayout{};
	SlotLayout hiddenLeftSlotLayout{};
	SlotLayout hiddenRightSlotLayout{};

	bool isChangeLane{ false };
	bool isAnimatingIncomingLane{ false };

	// front→out
	// incoming→front
	// の順で回転する

	// レーンの通常表示角度
	float frontFacingAngleDeg{ 0.0f };
	float outgoingLaneEndAngleDeg{ 90.0f };     ///< 画面から消えてくレーンの回転角度
	float incomingLaneStartAngleDeg{ -90.0f };  ///< 画面に入ってくるレーンの角度
};
struct CarouselHotBar : ObjectBase<CarouselHotBarData>
{
	using ObjectBase<CarouselHotBarData>::ObjectBase;
	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;
	void UpdateSlot();
	void UpdateUI();
	template <typename T> void SetOnChangedSelectedItemCallback(T&& _func);

	/// @brief スロットのフォーカスを右に進める
	void MoveFocusToRight();
	/// @brief スロットのフォーカスを左に進める
	void MoveFocusToLeft();
	/// @brief 現在選択中のスロットのアイテムを返す
	/// @return
	ItemId GetSelectedItemId();

	void MoveFocusImpl(int _dir);
	void OnChangedSelectedItem();

	bool CanRemoveSelectedItem(int _count = 1);
	void RemoveSelectedItem(int _count = 1);

	std::vector<ItemStack> GetAllSlotItem();

	bool CanRemoveItem(ItemId _id);
	void RemoveItem(ItemId _id);

	ItemLane& GetLane();
	size_t GetSlotIndex(const ItemLane& _lane, int _dir) const;

	void ActiveSlot(ItemLane& _lane, GameObject _slot, int _dir);

	void UpdateLaneFromPlayerBag();

	void SetSlotLayout(const nlohmann::json& _json, SlotData& _slotData, SlotLayout& _slotLayout);
	void AnimationSlot(SlotData& _slotData, SlotLayout& _fromSlotLayout, SlotLayout& _toSlotLayout, float _progress);

	void AnimationMoreThan4(float _progress);
	void AnimationOn3(float _progress);
	void AnimationOn2(float _progress);
	void AnimationLane(float _progress);
	void ChangeLane();
	bool isAnimation{ false };
	void Animation();
	void ResetAnimation();
	float elapsed{ 0.0f };
	float duration{ 0.5f };

	// アニメーション用
	int dir{ 0 };
	int baseLayerOrder{ 5 };
	// スロットの座標、サイズ
	Vec2 leftSlotBegin{};
	Vec2 rightSlotBegin{};
	Vec2 centerSlotBegin{};

	Vec2 leftSlotSize{};
	Vec2 rightSlotSize{};
	Vec2 centerSlotSize{};

	// アイテムの座標、サイズ
	Vec2 leftItemBegin{};
	Vec2 rightItemBegin{};
	Vec2 centerItemBegin{};

	Vec2 leftItemSize{};
	Vec2 rightItemSize{};
	Vec2 centerItemSize{};

	// スタック数の座標、サイズ
	Vec2 leftStackCountBegin{};
	Vec2 rightStackCountBegin{};
	Vec2 centerStackCountBegin{};

	Vec2 leftStackCountSize{};
	Vec2 rightStackCountSize{};
	Vec2 centerStackCountSize{};

	// スタック数のフォントサイズ
	float leftAndRightStackCountFontSize{};
	float centerStackCountFontSize{};

	Vec3 rotate{};
};

template <typename T>
inline void CarouselHotBar::SetOnChangedSelectedItemCallback(
    T&& _func)
{
	static_assert(std::is_invocable_v<T>);
	if constexpr (std::is_invocable_v<T>)
	{
		onChangeSelectedItem = std::forward<T>(_func);
	}
}
