#include "pch\pch.h"
#include "CarouselHotBar.h"
#include <Game/System/AbstructInputSystem.h>
#include <Game/Manager/AudioManager.h>
#include <Game/PlayScene/PlayerBag.h>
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
}

void CarouselHotBar::Update()
{
	usableLane.lane   = Get<PlayerBag>(playerBag).GetUsableItemStacks();
	materialLane.lane = Get<PlayerBag>(playerBag).GetMaterialItemStacks();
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
	if (Get<InputSystem>().GetKeyDown(KeyCode::L))
	{
		if (currentLane == USABLE)
		{
			currentLane = MATERIAL;
		}
		else
		{
			currentLane = USABLE;
		}
		Get<AudioManager>().Play(moveHotbarSlotSE);
		OnChangedSelectedItem();
	}
}

void CarouselHotBar::UpdateUI()
{
	auto& lane = GetLane();
	int idx    = lane.idx;
	if (lane.lane.empty())
		return;

	// 真ん中のスロット
	{
		ItemStack stack    = lane.lane[idx];
		SlotData& slotData = Get<Slot>(centerSlot).Data();

		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		itemData.id            = stack.id;
		ItemInfo info          = Get<ItemSystem>().GetInfo(itemData.id);
		itemData.image.texture = info._imageId;
	}

	// 左のスロット
	{
		if (idx == 0 && lane.lane.size() == 1)
		{
			Get<Slot>(leftSlot).SetActive(false);
			Get<SlotItem>(Get<Slot>(leftSlot).Data().slotItem).Reset();
		}
		else
		{
			Get<Slot>(leftSlot).SetActive(true);
			size_t laneIdx         = GetSlotIndex(lane, -1);
			ItemStack stack        = lane.lane[laneIdx];
			SlotData& slotData     = Get<Slot>(leftSlot).Data();
			SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
			itemData.id            = stack.id;
			ItemInfo info          = Get<ItemSystem>().GetInfo(itemData.id);
			itemData.image.texture = info._imageId;
		}
	}
	// 右のスロット
	{
		if (idx + 1 < lane.lane.size())
		{
			Get<Slot>(leftSlot).SetActive(true);
			size_t laneIdx         = GetSlotIndex(lane, 1);
			ItemStack stack        = lane.lane[laneIdx];
			SlotData& slotData     = Get<Slot>(rightSlot).Data();
			SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
			itemData.id            = stack.id;
			ItemInfo info          = Get<ItemSystem>().GetInfo(itemData.id);
			itemData.image.texture = info._imageId;
		}
		else
		{
			Get<Slot>(rightSlot).SetActive(false);
			Get<SlotItem>(Get<Slot>(rightSlot).Data().slotItem).Reset();
		}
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
	ItemLane& lane = GetLane();
	if (lane.lane.empty())
		return EMPTY_ITEM_ID;
	return lane.lane[lane.idx].id;
}

void CarouselHotBar::MoveFocusImpl(
    int _dir)
{
	if (_dir == 0)
		return;
	ItemLane& lane = GetLane();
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
	auto& lane    = GetLane();
	ItemType type = Get<ItemSystem>().GetInfo(lane.lane[lane.idx].id)._type;
	return (type != ItemType::Backpack);
}

void CarouselHotBar::RemoveSelectedItem(
    int _count)
{
	auto& lane = GetLane();

	lane.lane[lane.idx].count -= 1;
	if (lane.lane[lane.idx].count == 0)
	{
		ItemId id = lane.lane[lane.idx].id;
		auto itr  = std::find_if(
            lane.lane.begin(),
            lane.lane.end(),
            [id](ItemStack& _stack)
            {
                return _stack.id == id;
            });
		lane.lane.erase(itr);
		Get<PlayerBag>(playerBag).DiscardItem(id);
		lane.idx = std::clamp(lane.idx, 0, static_cast<int>(lane.lane.size() - 1));
	}
}

std::vector<ItemStack> CarouselHotBar::GetAllSlotItem()
{
	return std::vector<ItemStack>();
}

bool CarouselHotBar::CanRemoveItem(
    ItemId _id)
{
	auto& lane = GetLane();
	auto itr   = std::find_if(
        lane.lane.begin(),
        lane.lane.end(),
        [_id](ItemStack& _stack)
        {
            return _stack.id == _id;
        });
	return itr != lane.lane.end();
}

void CarouselHotBar::RemoveItem(
    ItemId _id)
{

	auto& lane = GetLane();
	auto itr   = std::find_if(
        lane.lane.begin(),
        lane.lane.end(),
        [_id](ItemStack& _stack)
        {
            return _stack.id == _id;
        });
	if (itr != lane.lane.end())
	{
		itr->count -= 1;
	}
	if (itr->count == 0)
	{
		lane.lane.erase(itr);
		Get<PlayerBag>(playerBag).DiscardItem(itr->id);
		lane.idx = std::clamp(lane.idx, 0, static_cast<int>(lane.lane.size() - 1));
	}
}

ItemLane& CarouselHotBar::GetLane()
{
	if (currentLane == USABLE)
	{
		return usableLane;
	}
	else
	{
		return materialLane;
	}
}

size_t CarouselHotBar::GetSlotIndex(
    ItemLane& _lane,
    int _dir)
{
	_lane.idx += _dir;
	_lane.idx = (_lane.idx + _lane.lane.size()) % _lane.lane.size();
	return _lane.idx;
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
