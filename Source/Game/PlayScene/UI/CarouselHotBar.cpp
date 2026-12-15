#include "pch\pch.h"
#include "CarouselHotBar.h"
#include <Game/System/AbstructInputSystem.h>
#include <Game/Manager/AudioManager.h>
#include <ranges>
#include <fstream>
#include <nlohmann-json/json.hpp>
#include <algorithm>
namespace
{
	constexpr size_t USABLE_LANE{ 0 };
	constexpr size_t MATERIAL_LANE{ 1 };
	int GetLaneIdx(
	    ItemType _type)
	{
		switch (_type)
		{
		case ItemType::Weapons:
		case ItemType::Tools:
		case ItemType::WeaponBow:
		case ItemType::Shield:
			return 0;
		case ItemType::Arrow:
		case ItemType::Consumables:
		case ItemType::Medicals:
			return 1;
		default:
			return -1;
		}
		return -1;
	}
	bool CannotStack(
	    ItemType _type)
	{
		switch (_type)
		{
		case ItemType::Shield:
		case ItemType::Weapons:
		case ItemType::WeaponBow:
		case ItemType::Tools:
		case ItemType::Backpack:
			return true;
		default:
			return false;
		}
		return false;
	}
}  // namespace
void CarouselHotBar::Start()
{
	std::ifstream i("UI/Carousel.json");
	nlohmann::json j;
	i >> j;
	j = j["carousel"]["children"];
	{

		nlohmann::json center = j["center"]["children"];
		centerSlot            = GetScene().Instantiate<Slot>(slotTexture);
		SlotData& slotData    = Get<Slot>(centerSlot).Data();
		from_json_UITransform(center["slot"], slotData.transform);
		slotData.slotItem      = GetScene().Instantiate<SlotItem>();
		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		from_json_UITransform(center["icon"], itemData.transform);
		itemData.transform.layerOrder = 5;
		itemData.objItemCount         = GetScene().Instantiate<SlotItemCount>();
	}
	{
		nlohmann::json left = j["left"]["children"];
		leftSlot            = GetScene().Instantiate<Slot>(slotTexture);
		SlotData& slotData  = Get<Slot>(leftSlot).Data();
		from_json_UITransform(left["slot"], slotData.transform);
		slotData.slotItem      = GetScene().Instantiate<SlotItem>();
		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		from_json_UITransform(left["icon"], itemData.transform);
		itemData.transform.layerOrder = 5;
		itemData.objItemCount         = GetScene().Instantiate<SlotItemCount>();
	}
	{
		nlohmann::json right = j["right"]["children"];
		rightSlot            = GetScene().Instantiate<Slot>(slotTexture);
		SlotData& slotData   = Get<Slot>(rightSlot).Data();
		from_json_UITransform(right["slot"], slotData.transform);
		slotData.slotItem      = GetScene().Instantiate<SlotItem>();
		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		from_json_UITransform(right["icon"], itemData.transform);
		itemData.transform.layerOrder = 5;
		itemData.objItemCount         = GetScene().Instantiate<SlotItemCount>();
	}
	// TODO:スタック数

	SetItemToLane(19);
}

void CarouselHotBar::Update()
{
	UpdateUI();
}

void CarouselHotBar::UpdateSlot()
{
	auto uiInput = Get<AbstructInputSystem>().GetUIInput();
	if (Get<InputSystem>().GetKeyDown(KeyCode::I) || uiInput->IsMovedLeftTab())
	{
		MoveFocusToLeft();
		// SEを再生
		Get<AudioManager>().Play(moveHotbarSlotSE);

		OnChangedSelectedItem();
	}
	if (Get<InputSystem>().GetKeyDown(KeyCode::O) || uiInput->IsMovedRightTab())
	{
		MoveFocusToRight();
		// SEを再生
		Get<AudioManager>().Play(moveHotbarSlotSE);
		OnChangedSelectedItem();
	}
}

void CarouselHotBar::UpdateUI()
{
	int idx = usableLane.idx;

	if (usableLane.lane.empty())
		return;

	{
		ItemStack stack    = usableLane.lane[idx];
		SlotData& slotData = Get<Slot>(centerSlot).Data();

		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		itemData.id            = stack.id;
		ItemInfo info          = Get<ItemSystem>().GetInfo(itemData.id);
		itemData.image.texture = info._imageId;
	}

	if (idx == 0)
	{
		Get<Slot>(leftSlot).SetActive(false);
		Get<SlotItem>(Get<Slot>(leftSlot).Data().slotItem).Reset();
	}
	else
	{
		Get<Slot>(leftSlot).SetActive(true);
		ItemStack stack        = usableLane.lane[idx - 1];
		SlotData& slotData     = Get<Slot>(leftSlot).Data();
		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		itemData.id            = stack.id;
		ItemInfo info          = Get<ItemSystem>().GetInfo(itemData.id);
		itemData.image.texture = info._imageId;
	}

	{
		if (idx + 1 < usableLane.lane.size())
		{
			ItemStack stack        = usableLane.lane[idx + 1];
			SlotData& slotData     = Get<Slot>(rightSlot).Data();
			SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
			itemData.id            = stack.id;
			ItemInfo info          = Get<ItemSystem>().GetInfo(itemData.id);
			itemData.image.texture = info._imageId;
		}
		// if (idx )
	}
}

void CarouselHotBar::SetItem(
    ItemId _id)
{
	int idx = GetLaneIdx(Get<ItemSystem>().GetInfo(_id)._type);
	if (idx == -1)
		return;

	SetItemToLane(_id);
}

void CarouselHotBar::SetItemToLane(
    ItemId _id)
{
	auto& lane = usableLane.lane;
	auto itr   = std::find_if(
        lane.begin(),
        lane.end(),
        [_id](ItemStack& _stack)
        {
            return _stack.id == _id;
        });
	if (itr == lane.end())
	{
		lane.push_back(ItemStack{ .id = _id, .count = 1 });
		return;
	}
	ItemId id     = itr->id;
	ItemInfo info = Get<ItemSystem>().GetInfo(_id);
	if (CannotStack(info._type) == false)
	{
		itr->count += 1;
	}
}

void CarouselHotBar::MoveFocusToRight()
{
	MoveFocusImpl(1);
}

void CarouselHotBar::MoveFocusToLeft()
{
	MoveFocusImpl(-1);
}

ItemId CarouselHotBar::GetSelectedItemId()
{
	return usableLane.lane[usableLane.idx].id;
}

void CarouselHotBar::MoveFocusImpl(
    int _dir)
{
	if (_dir == 0)
		return;
	ItemLane& lane = currentLane == 0 ? usableLane : materialLane;
	if (lane.lane.empty())
		return;
	// 移動前の選択スロットを保存
	int previousSlotIdx = lane.idx;

	// 選択スロットを移動
	lane.idx += _dir;
	lane.idx = (lane.idx + lane.lane.size()) % lane.lane.size();
}

void CarouselHotBar::OnChangedSelectedItem()
{
	if (onChangeSelectedItem)
		onChangeSelectedItem();
}

bool CarouselHotBar::CanRemoveSelectedItem(
    int _count)
{
	auto& lane    = materialLane.lane;
	ItemType type = Get<ItemSystem>().GetInfo(lane[materialLane.idx].id)._type;
	return (type != ItemType::Backpack);
}

void CarouselHotBar::RemoveSelectedItem(
    int _count)
{
	auto& lane = usableLane.lane;
	lane[usableLane.idx].count -= 1;
	if (lane[usableLane.idx].count == 0)
	{
		ItemId id = lane[usableLane.idx].id;
		auto itr  = std::find_if(
            lane.begin(),
            lane.end(),
            [id](ItemStack& _stack)
            {
                return _stack.id == id;
            });
		usableLane.lane.erase(itr);
		usableLane.idx = std::clamp(usableLane.idx, 0, static_cast<int>(usableLane.lane.size() - 1));
	}
}

bool CarouselHotBar::TrySetItem(
    ItemId _id)
{
	auto& lane = usableLane.lane;
	auto itr   = std::find_if(
        lane.begin(),
        lane.end(),
        [_id](ItemStack& _stack)
        {
            return _stack.id == _id;
        });
	if (itr == lane.end())
	{
		lane.push_back(ItemStack{ .id = _id, .count = 1 });
		return true;
	}
	else
	{
		return false;
	}
	ItemId id     = itr->id;
	ItemInfo info = Get<ItemSystem>().GetInfo(_id);
	if (CannotStack(info._type) == false)
	{
		itr->count += 1;
	}
}

std::vector<ItemStack> CarouselHotBar::GetAllSlotItem()
{
	return std::vector<ItemStack>();
}

void CarouselHotBar::ClearAllSlotItem() {}

bool CarouselHotBar::CanRemoveItem(
    ItemType _itemType,
    int _count)
{

	return false;
}

bool CarouselHotBar::CanRemoveItem(
    ItemId _id)
{
	auto itr = std::find_if(
	    usableLane.lane.begin(),
	    usableLane.lane.end(),
	    [_id](ItemStack& _stack)
	    {
		    return _stack.id == _id;
	    });
	return itr != usableLane.lane.end();
}

void CarouselHotBar::RemoveItem(
    ItemId _id)
{
	auto itr = std::find_if(
	    usableLane.lane.begin(),
	    usableLane.lane.end(),
	    [_id](ItemStack& _stack)
	    {
		    return _stack.id == _id;
	    });
	if (itr != usableLane.lane.end())
	{
		itr->count -= 1;
	}
	if (itr->count == 0)
	{
		usableLane.lane.erase(itr);
		usableLane.idx = std::clamp(usableLane.idx, 0, static_cast<int>(usableLane.lane.size() - 1));
	}
}

void CarouselHotBar::RemoveItem(
    ItemType _itemType,
    int _count)
{
}

void SlotItem::Reset()
{
	id                                                   = EMPTY_ITEM_ID;
	image.texture                                        = Get<ItemSystem>().GetInfo(id)._imageId;
	Get<SlotItemCount>(objItemCount).Data().text.content = "";
	count                                                = 0;
}

CarouselHotBarData::CarouselHotBarData(
    GameObject _playerBag) :
    playerBag{ _playerBag }
{
}
