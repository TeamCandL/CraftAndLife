#include "pch\pch.h"
#include "CarouselHotBar.h"
#include <Game/System/AbstructInputSystem.h>
#include <Game/Manager/AudioManager.h>
#include <ranges>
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
void CarouselHotBar::Start() {}

void CarouselHotBar::Update()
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

void CarouselHotBar::UpdateUI() {}

void CarouselHotBar::SetItem(
    ItemId _id)
{
	int idx = GetLaneIdx(Get<ItemSystem>().GetInfo(_id)._type);
	if (idx == -1)
		return;

	if (MATERIAL_LANE == idx)
	{
		SetItemToLane(_id);
	}
}

void CarouselHotBar::SetItemToLane(
    ItemId _id)
{
	auto& lane = materialLane.lane;
	auto itr   = std::find_if(
        lane.begin(),
        lane.end(),
        [_id](ItemStack& _stack)
        {
            _stack.id == _id;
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