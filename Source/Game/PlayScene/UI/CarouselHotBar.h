#pragma once
#include <Game/Game.h>
#include <bitset>
#include <Game/PlayScene/ItemSystem.h>
#include <Game/UI/ImageObject.h>
#include <Game/UI/TextObject.h>

struct SlotItemData
{
	Component<UITransform> transform{};
	Component<UIImage> image{};
	GameObject objItemCount{};
};

struct SlotItem : ObjectBase<SlotItemData>
{
	using ObjectBase<SlotItemData>::ObjectBase;
	void Reset();
	void CalculateUIWorld();
};

struct SlotData
{
	SlotData(
	    const Resource<Texture> _textureResource) :
	    image{ _textureResource }
	{
	}

	Component<UITransform> transform{};
	Component<UIImage> image{};
	GameObject slotItem{};
	bool selected{ false };
	bool unusable{ false };
	std::bitset<ItemType::ItemTypeMax> flag{};
};
struct Slot : ObjectBase<SlotData>
{
	using ObjectBase<SlotData>::ObjectBase;
	void CalculateUIWorld();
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

	bool isAnimation{ false };
	void Animation();
	void ResetAnimation();
	GameObject testObj{};
	Vec2 begin{};
	Vec2 end{};
	float elapsed{ 0.0f };
	float duration{ 0.5f };
	float beginSize{};
	float endSize{};

	// アニメーション用
	int dir{ 0 };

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
