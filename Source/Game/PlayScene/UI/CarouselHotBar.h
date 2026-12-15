#pragma once
#include <Game/Game.h>
#include <bitset>
#include <Game/PlayScene/ItemSystem.h>
#include <Game/UI/ImageObject.h>
#include <Game/UI/TextObject.h>

struct SlotItemCountData
{
	Component<UITransform> transform{};
	Component<UIText> text{};
};
struct SlotItemCount : ObjectBase<SlotItemCountData>
{
	using ObjectBase<SlotItemCountData>::ObjectBase;
};
struct SlotItemData
{
	ItemId id{ 0 };
	int count{ 0 };

	Component<UITransform> transform{};
	Component<UIImage> image{};
	GameObject objItemCount{};
};

struct SlotItem : ObjectBase<SlotItemData>
{
	using ObjectBase<SlotItemData>::ObjectBase;
	void Reset();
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
	GameObject playerBag{};
	ItemLane usableLane;
	ItemLane materialLane;
	int currentLane{ 0 };
};
struct CarouselHotBar : ObjectBase<CarouselHotBarData>
{
	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;
	void UpdateSlot();
	void UpdateUI();
	void SetItem(ItemId _id);
	void SetItemToLane(ItemId _id);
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

	/// @brief ホットバーにアイテムの追加を試みる。アイテムの種類に応じて、どのスロットに入れるかは自動で決める
	/// @param _id
	/// @return 追加できた場合はtrue
	bool TrySetItem(ItemId _id);

	std::vector<ItemStack> GetAllSlotItem();
	void ClearAllSlotItem();

	bool CanRemoveItem(ItemType _itemType, int _count = 0);
	bool CanRemoveItem(ItemId _id);
	void RemoveItem(ItemId _id);
	void RemoveItem(ItemType _itemType, int _count = 0);

	SlotItemData& GetSlotItemData(int _idx);
	size_t GetSlotIndexFrom(ItemType _itemType);
	GameObject GetSlot(ItemType _itemType);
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
