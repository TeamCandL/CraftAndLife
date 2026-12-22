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
	Vec2 Lerp(
	    const Vec2& begin,
	    const Vec2& end,
	    float t)
	{
		return begin + ((end - begin) * t);
	}
	void LerpFontSize(
	    TextObject& _textObj,
	    const float _a,
	    const float _b,
	    const float _t)
	{
		DWRITE_TEXT_ALIGNMENT alignment = _textObj.Data().text.font.Get().pTextFormat->GetTextAlignment();
		float size                      = _a + ((_b - _a) * _t);
		FontLoadConfig config;
		// 小数点切り捨て(大量にフォントリソースが生成されるの防ぐ)
		config.fontSize      = std::trunc(size);
		config.textAlignment = alignment;
		Resource<Font> resFont{ config };
		_textObj.Data().text.font = resFont;
	}
}  // namespace

void CarouselHotBar::Start()
{
	begin.x                                            = 400.0f;
	begin.y                                            = 500.0f;
	end.x                                              = 800.0f;
	end.y                                              = 500.0f;
	beginSize                                          = 24.0f;
	endSize                                            = 72.0f;
	testObj                                            = GetScene().Instantiate<TextObject>();
	Get<TextObject>(testObj).Data().transform.position = begin;
	Get<TextObject>(testObj).Data().transform.scale    = Vec2(1000.0f, 1000.0f);
	Get<TextObject>(testObj).Data().text.content       = "aiueo";

	std::ifstream i("UI/Carousel.json");
	nlohmann::json j;
	i >> j;
	j = j["carousel"]["children"];

	// 真ん中のスロット
	{
		nlohmann::json center = j["center"]["children"];
		centerSlot            = GetScene().Instantiate<Slot>(slotTexture);
		SlotData& slotData    = Get<Slot>(centerSlot).Data();
		from_json_UITransform(center["slot"], slotData.transform);
		// 座標とサイズ
		centerSlotBegin = slotData.transform.position;
		centerSlotSize  = slotData.transform.scale;

		slotData.slotItem      = GetScene().Instantiate<SlotItem>();
		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		from_json_UITransform(center["icon"], itemData.transform);
		itemData.transform.layerOrder = 5;
		centerItemBegin               = itemData.transform.position;
		centerItemSize                = itemData.transform.scale;

		// スタック数
		itemData.objItemCount                  = GetScene().Instantiate<TextObject>();
		TextObjectData& itemCountTextData      = Get<TextObject>(itemData.objItemCount).Data();
		itemCountTextData.transform.layerOrder = 6;
		from_json(center["stack_count"], itemCountTextData);
		centerStackCountBegin    = itemCountTextData.transform.position;
		centerStackCountSize     = itemCountTextData.transform.scale;
		centerStackCountFontSize = itemCountTextData.text.font.Get().pTextFormat->GetFontSize();

		// ボタン
		centerSlotButton         = GetScene().Instantiate<ImageObject>("Image/UI/button_rt.png");
		ImageObjectData& btnData = Get<ImageObject>(centerSlotButton).Data();
		from_json_UITransform(center["button"], btnData.transform);
	}
	// 左のスロット
	{
		nlohmann::json left = j["left"]["children"];
		leftSlot            = GetScene().Instantiate<Slot>(slotTexture);
		SlotData& slotData  = Get<Slot>(leftSlot).Data();
		from_json_UITransform(left["slot"], slotData.transform);
		// 座標とサイズ
		leftSlotBegin = slotData.transform.position;
		leftSlotSize  = slotData.transform.scale;

		slotData.slotItem      = GetScene().Instantiate<SlotItem>();
		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		from_json_UITransform(left["icon"], itemData.transform);
		itemData.transform.layerOrder = 5;
		leftItemBegin                 = itemData.transform.position;
		leftItemSize                  = itemData.transform.scale;

		// スタック数
		itemData.objItemCount                  = GetScene().Instantiate<TextObject>();
		TextObjectData& itemCountTextData      = Get<TextObject>(itemData.objItemCount).Data();
		itemCountTextData.transform.layerOrder = 6;
		from_json(left["stack_count"], itemCountTextData);
		leftStackCountBegin            = itemCountTextData.transform.position;
		leftStackCountSize             = itemCountTextData.transform.scale;
		leftAndRightStackCountFontSize = itemCountTextData.text.font.Get().pTextFormat->GetFontSize();

		// ボタン
		leftSlotButton           = GetScene().Instantiate<ImageObject>("Image/UI/button_lb.png");
		ImageObjectData& btnData = Get<ImageObject>(leftSlotButton).Data();
		from_json_UITransform(left["button"], btnData.transform);

		leftArrow                  = GetScene().Instantiate<ImageObject>("Image/UI/arrow_left.png");
		ImageObjectData& arrowData = Get<ImageObject>(leftArrow).Data();
		from_json_UITransform(left["arrow"], arrowData.transform);
	}
	// 右のスロット
	{
		nlohmann::json right = j["right"]["children"];
		rightSlot            = GetScene().Instantiate<Slot>(slotTexture);
		SlotData& slotData   = Get<Slot>(rightSlot).Data();
		from_json_UITransform(right["slot"], slotData.transform);
		// 座標とサイズ
		rightSlotBegin = slotData.transform.position;
		rightSlotSize  = slotData.transform.scale;

		slotData.slotItem      = GetScene().Instantiate<SlotItem>();
		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		from_json_UITransform(right["icon"], itemData.transform);
		itemData.transform.layerOrder = 5;
		rightItemBegin                = itemData.transform.position;
		rightItemSize                 = itemData.transform.scale;

		// スタック数
		itemData.objItemCount                  = GetScene().Instantiate<TextObject>();
		TextObjectData& itemCountTextData      = Get<TextObject>(itemData.objItemCount).Data();
		itemCountTextData.transform.layerOrder = 6;
		from_json(right["stack_count"], itemCountTextData);
		rightStackCountBegin = itemCountTextData.transform.position;
		rightStackCountSize  = itemCountTextData.transform.scale;

		// ボタン
		rightSlotButton          = GetScene().Instantiate<ImageObject>("Image/UI/button_rb.png");
		ImageObjectData& btnData = Get<ImageObject>(rightSlotButton).Data();
		from_json_UITransform(right["button"], btnData.transform);

		rightArrow                 = GetScene().Instantiate<ImageObject>("Image/UI/arrow_right.png");
		ImageObjectData& arrowData = Get<ImageObject>(rightArrow).Data();
		from_json_UITransform(right["arrow"], arrowData.transform);
	}
	// レーン変更
	{
		nlohmann::json laneChange = j["lane_change"]["children"];
		laneChangeButton          = GetScene().Instantiate<ImageObject>("Image/UI/button_y.png");
		ImageObjectData& btnData  = Get<ImageObject>(laneChangeButton).Data();
		from_json_UITransform(laneChange["button"], btnData.transform);

		laneChangeSquare            = GetScene().Instantiate<ImageObject>("Image/UI/lane_change_square.png");
		ImageObjectData& squareData = Get<ImageObject>(laneChangeSquare).Data();
		from_json_UITransform(laneChange["square"], squareData.transform);

		laneChangeArrow            = GetScene().Instantiate<ImageObject>("Image/UI/lane_change_arrow.png");
		ImageObjectData& arrowData = Get<ImageObject>(laneChangeArrow).Data();
		from_json_UITransform(laneChange["arrow"], arrowData.transform);
	}

	// アイテム捨てるUI
	{
		nlohmann::json itemThrow = j["item_throw"]["children"];

		itemThrowButton             = GetScene().Instantiate<ImageObject>("Image/UI/button_b.png");
		ImageObjectData& buttonData = Get<ImageObject>(itemThrowButton).Data();
		from_json_UITransform(itemThrow["button"], buttonData.transform);

		itemThrowIcon             = GetScene().Instantiate<ImageObject>("Image/UI/item_throw_icon.png");
		ImageObjectData& iconData = Get<ImageObject>(itemThrowIcon).Data();
		from_json_UITransform(itemThrow["icon"], iconData.transform);
	}
}

void CarouselHotBar::Update()
{
	UpdateLaneFromPlayerBag();
	if ((elapsed / duration) >= 1.0f)
	{
		ResetAnimation();
		MoveFocusImpl(dir);
		OnChangedSelectedItem();
	}
	UpdateUI();

	if (isAnimation)
	{
		elapsed += Get<DeltaTime>();
		Animation();
	}
	ImGui::Begin("Slot");
	// usableLane.idx
	size_t idx0 = GetSlotIndex(usableLane, -1);
	ImGui::Text("left %lu", idx0);
	size_t idx1 = GetSlotIndex(usableLane, 0);
	ImGui::Text("center %lu", idx1);
	size_t idx2 = GetSlotIndex(usableLane, 1);
	ImGui::Text("right %lu", idx2);
	ImGui::End();
}

void CarouselHotBar::UpdateSlot()
{
	auto uiInput = Get<AbstructInputSystem>().GetUIInput();

	if (isAnimation == false)
	{
		if (Get<InputSystem>().GetKeyDown(KeyCode::I) || uiInput->IsMovedLeftTab())
		{
			isAnimation = true;
			ResetAnimation();
			dir = -1;
			// MoveFocusToLeft();
			//  SEを再生
			Get<AudioManager>().Play(moveHotbarSlotSE);

			// OnChangedSelectedItem();
		}
		if (Get<InputSystem>().GetKeyDown(KeyCode::O) || uiInput->IsMovedRightTab())
		{
			isAnimation = true;
			ResetAnimation();
			dir = 1;
			// MoveFocusToRight();
			//  SEを再生
			Get<AudioManager>().Play(moveHotbarSlotSE);
			// OnChangedSelectedItem();
		}
		// レーン切り替え
		if (Get<InputSystem>().GetKeyDown(KeyCode::L))
		{
			auto& prevLane = GetLane();

			ItemId prevId = prevLane.GetSelectedItemId();
			if (currentLane == USABLE)
			{
				currentLane       = MATERIAL;
				materialLane.lane = Get<PlayerBag>(playerBag).GetMaterialItemStacks();
			}
			else
			{
				currentLane     = USABLE;
				usableLane.lane = Get<PlayerBag>(playerBag).GetUsableItemStacks();
			}

			auto& currLane = GetLane();
			ItemId currId  = currLane.GetSelectedItemId();

			if (prevId != currId)
			{
				OnChangedSelectedItem();
			}

			Get<AudioManager>().Play(moveHotbarSlotSE);
		}
	}
}

void CarouselHotBar::UpdateUI()
{
	auto& lane = GetLane();
	int idx    = lane.idx;

	if (lane.lane.empty())
	{
		// 真ん中のスロットを空で表示
		Get<SlotItem>(Get<Slot>(centerSlot).Data().slotItem).Reset();

		// 左のスロット 非表示
		Get<Slot>(leftSlot).SetActive(false);
		Get<SlotItem>(Get<Slot>(leftSlot).Data().slotItem).Reset();

		// 右のスロット 非表示
		Get<Slot>(rightSlot).SetActive(false);
		Get<SlotItem>(Get<Slot>(rightSlot).Data().slotItem).Reset();
		return;
	}
	// アイテム数が1
	else if (lane.lane.size() == 1)
	{
		// 真ん中スロット 表示
		ActiveSlot(lane, centerSlot, 0);

		// 左のスロット 非表示
		Get<Slot>(leftSlot).SetActive(false);
		Get<SlotItem>(Get<Slot>(leftSlot).Data().slotItem).Reset();

		// 右のスロット 非表示
		Get<Slot>(rightSlot).SetActive(false);
		Get<SlotItem>(Get<Slot>(rightSlot).Data().slotItem).Reset();
	}
	// アイテム数が2
	else if (lane.lane.size() == 2)
	{
		// 真ん中スロット 表示
		ActiveSlot(lane, centerSlot, 0);

		if (idx == 0)
		{
			// 左のスロット 非表示
			Get<Slot>(leftSlot).SetActive(false);
			Get<SlotItem>(Get<Slot>(leftSlot).Data().slotItem).Reset();

			// 右のスロット 表示
			ActiveSlot(lane, rightSlot, 1);
		}
		if (idx == 1)
		{
			// 左のスロット 非表示
			ActiveSlot(lane, leftSlot, -1);

			// 右のスロット 表示
			Get<Slot>(rightSlot).SetActive(false);
			Get<SlotItem>(Get<Slot>(rightSlot).Data().slotItem).Reset();
		}
	}
	// アイテム数が3以上
	else
	{
		// 真ん中、左、右のスロット 表示
		ActiveSlot(lane, centerSlot, 0);
		ActiveSlot(lane, leftSlot, -1);
		ActiveSlot(lane, rightSlot, 1);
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

	// 選択スロットを移動
	lane.idx -= _dir;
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
	auto& lane            = GetLane();
	ItemId selectedItemId = lane.GetSelectedItemId();
	if (selectedItemId == EMPTY_ITEM_ID)
		return false;
	ItemType type = Get<ItemSystem>().GetInfo(selectedItemId)._type;
	return (type != ItemType::Backpack);
}

void CarouselHotBar::RemoveSelectedItem(
    int _count)
{
	// 選択中のアイテムをバッグから削除
	auto& lane = GetLane();
	ItemId id  = lane.lane[lane.idx].id;
	Get<PlayerBag>(playerBag).DiscardItem(id);
	// レーンを更新
	UpdateLaneFromPlayerBag();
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
		Get<PlayerBag>(playerBag).DiscardItem(itr->id);
		UpdateLaneFromPlayerBag();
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
    const ItemLane& _lane,
    int _dir) const
{
	int idx = _lane.idx + _dir;
	idx     = (idx + _lane.lane.size()) % _lane.lane.size();
	return idx;
}

void CarouselHotBar::ActiveSlot(
    ItemLane& _lane,
    GameObject _slot,
    int _dir)
{
	Get<Slot>(_slot).SetActive(true);
	size_t laneIdx     = GetSlotIndex(_lane, _dir);
	ItemStack stack    = _lane.lane[laneIdx];
	SlotData& slotData = Get<Slot>(_slot).Data();

	SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
	ItemInfo info          = Get<ItemSystem>().GetInfo(stack.id);
	itemData.image.texture = info._imageId;

	TextObjectData& itemCountData = Get<TextObject>(itemData.objItemCount).Data();
	// スロットのアイテム数のテキスト
	std::string itemCountStr = "";
	ItemType type            = Get<ItemSystem>().GetInfo(stack.id)._type;
	if (Get<InputSystem>().GetKeyDown(KeyCode::P))
	{
		FontLoadConfig config;
		config.fontSize = 72;
		Resource<Font> resf{ config };
		itemCountData.text.font = resf;
	}
	if (CannotStack(type) == false && stack.id != EMPTY_ITEM_ID)
	{
		itemCountStr = std::to_string(stack.count);
	}
	itemCountData.text.content = itemCountStr;
}

void CarouselHotBar::UpdateLaneFromPlayerBag()
{
	auto& lane = GetLane();

	ItemId prevId = lane.GetSelectedItemId();

	if (currentLane == USABLE)
	{
		lane.lane = Get<PlayerBag>(playerBag).GetUsableItemStacks();
	}
	if (currentLane == MATERIAL)
	{
		lane.lane = Get<PlayerBag>(playerBag).GetMaterialItemStacks();
	}

	auto itr = std::find_if(
	    lane.lane.begin(),
	    lane.lane.end(),
	    [prevId](const ItemStack& _stack)
	    {
		    return _stack.id == prevId;
	    });

	if (itr != lane.lane.end())
	{
		std::size_t index = std::distance(lane.lane.begin(), itr);
		lane.idx          = index;
	}
	else
	{
		if (lane.lane.empty() == false)
		{
			lane.idx = std::clamp(lane.idx, 0, static_cast<int>(lane.lane.size() - 1));
		}
		OnChangedSelectedItem();
	}
}

void CarouselHotBar::Animation()
{
	const float PROGRESS = elapsed / duration;
	auto& collection     = GetScene().RefGameObjectCollection();
	if (PROGRESS >= 1.0f)
	{
		isAnimation = false;
		return;
	}
	auto lerpTransform = [](UITransform& _transform,
	                        const Vec2& _beginPos,
	                        const Vec2& _endPos,
	                        const Vec2& _beginSize,
	                        const Vec2& _endSize,
	                        float _t)
	{
		Vec2 point          = Lerp(_beginPos, _endPos, _t);
		Vec2 size           = Lerp(_beginSize, _endSize, _t);
		_transform.position = point;
		_transform.scale    = size;
	};
	// 右方向
	// ・左スロット:   左→まんなか　
	// ・真ん中スロット まんなか→右
	// ・右スロット :   右→？
	if (dir == 1)
	{
		{
			// 左スロット
			SlotData& leftSlotData = Get<Slot>(leftSlot).Data();
			lerpTransform(
			    leftSlotData.transform,
			    leftSlotBegin,
			    centerSlotBegin,
			    leftSlotSize,
			    centerSlotSize,
			    PROGRESS);

			// アイテム画像
			SlotItemData& itemData = Get<SlotItem>(leftSlotData.slotItem).Data();
			lerpTransform(itemData.transform, leftItemBegin, centerItemBegin, leftItemSize, centerItemSize, PROGRESS);

			// スタック数
			UITransform& itemCountTransform = Get<TextObject>(itemData.objItemCount).Data().transform;
			lerpTransform(
			    itemCountTransform,
			    leftStackCountBegin,
			    centerStackCountBegin,
			    leftStackCountSize,
			    centerStackCountSize,
			    PROGRESS);

			// スタック数のフォントサイズ
			LerpFontSize(
			    Get<TextObject>(itemData.objItemCount),
			    leftAndRightStackCountFontSize,
			    centerStackCountFontSize,
			    PROGRESS);
		}
		{
			// 真ん中スロット
			SlotData& centerSlotData = Get<Slot>(centerSlot).Data();
			lerpTransform(
			    centerSlotData.transform,
			    centerSlotBegin,
			    rightSlotBegin,
			    centerSlotSize,
			    rightSlotSize,
			    PROGRESS);
			// 座標

			// アイテム画像
			SlotItemData& itemData = Get<SlotItem>(centerSlotData.slotItem).Data();
			lerpTransform(itemData.transform, centerItemBegin, rightItemBegin, centerItemSize, rightItemSize, PROGRESS);

			// スタック数
			UITransform& itemCountTransform = Get<TextObject>(itemData.objItemCount).Data().transform;
			lerpTransform(
			    itemCountTransform,
			    centerStackCountBegin,
			    rightStackCountBegin,
			    centerStackCountSize,
			    rightStackCountSize,
			    PROGRESS);

			// スタック数のフォントサイズ
			LerpFontSize(
			    Get<TextObject>(itemData.objItemCount),
			    centerStackCountFontSize,
			    leftAndRightStackCountFontSize,
			    PROGRESS);
		}
		{
			// 右スロット
			SlotData& rightSlotData = Get<Slot>(rightSlot).Data();
			lerpTransform(
			    rightSlotData.transform,
			    rightSlotBegin,
			    leftSlotBegin,
			    rightSlotSize,
			    leftSlotSize,
			    PROGRESS);
			// アイテム画像
			SlotItemData& itemData = Get<SlotItem>(rightSlotData.slotItem).Data();
			lerpTransform(itemData.transform, rightItemBegin, leftItemBegin, rightItemSize, leftItemSize, PROGRESS);

			// スタック数
			UITransform& itemCountTransform = Get<TextObject>(itemData.objItemCount).Data().transform;
			lerpTransform(
			    itemCountTransform,
			    rightStackCountBegin,
			    leftStackCountBegin,
			    rightStackCountSize,
			    leftStackCountSize,
			    PROGRESS);

			// 左右スロットの移動なので、フォントサイズの変化は無し
		}
	}

	// 左方向
	// ・左スロット : 左→？
	// ・真ん中スロット : まんなか→左
	// ・右スロット : 右→まんなか
	if (dir == -1)
	{
		{
			// 真ん中スロット
			SlotData& centerSlotData = Get<Slot>(centerSlot).Data();
			lerpTransform(
			    centerSlotData.transform,
			    centerSlotBegin,
			    leftSlotBegin,
			    centerSlotSize,
			    leftSlotSize,
			    PROGRESS);

			// アイテム画像
			SlotItemData& itemData = Get<SlotItem>(centerSlotData.slotItem).Data();
			lerpTransform(itemData.transform, centerItemBegin, leftItemBegin, centerItemSize, leftItemSize, PROGRESS);

			// スタック数
			UITransform& itemCountTransform = Get<TextObject>(itemData.objItemCount).Data().transform;
			lerpTransform(
			    itemCountTransform,
			    centerStackCountBegin,
			    leftStackCountBegin,
			    centerStackCountSize,
			    leftStackCountSize,
			    PROGRESS);

			// スタック数のフォントサイズ
			LerpFontSize(
			    Get<TextObject>(itemData.objItemCount),
			    centerStackCountFontSize,
			    leftAndRightStackCountFontSize,
			    PROGRESS);
		}
		{
			// 右スロット
			SlotData& rightSlotData = Get<Slot>(rightSlot).Data();

			lerpTransform(
			    rightSlotData.transform,
			    rightSlotBegin,
			    centerSlotBegin,
			    rightSlotSize,
			    centerSlotSize,
			    PROGRESS);
			// アイテム画像
			SlotItemData& itemData = Get<SlotItem>(rightSlotData.slotItem).Data();
			lerpTransform(itemData.transform, rightItemBegin, centerItemBegin, rightItemSize, centerItemSize, PROGRESS);

			// スタック数
			UITransform& itemCountTransform = Get<TextObject>(itemData.objItemCount).Data().transform;
			lerpTransform(
			    itemCountTransform,
			    rightStackCountBegin,
			    centerStackCountBegin,
			    rightStackCountSize,
			    centerStackCountSize,
			    PROGRESS);

			// スタック数のフォントサイズ
			LerpFontSize(
			    Get<TextObject>(itemData.objItemCount),
			    leftAndRightStackCountFontSize,
			    centerStackCountFontSize,
			    PROGRESS);
		}
		{
			// 左スロット
			SlotData& leftSlotData = Get<Slot>(leftSlot).Data();
			lerpTransform(leftSlotData.transform, leftSlotBegin, rightSlotBegin, leftSlotSize, rightSlotSize, PROGRESS);
			// アイテム画像
			SlotItemData& itemData = Get<SlotItem>(leftSlotData.slotItem).Data();
			lerpTransform(itemData.transform, leftItemBegin, rightItemBegin, leftItemSize, rightItemSize, PROGRESS);

			// スタック数
			UITransform& itemCountTransform = Get<TextObject>(itemData.objItemCount).Data().transform;
			lerpTransform(
			    itemCountTransform,
			    leftStackCountBegin,
			    rightStackCountBegin,
			    leftStackCountSize,
			    rightStackCountSize,
			    PROGRESS);

			// 左右スロットの移動なので、フォントサイズの変化は無し
		}
	}
	Slot& lSlot = Get<Slot>(leftSlot);
	Get<SlotItem>(lSlot.Data().slotItem).CalculateUIWorld();
	lSlot.CalculateUIWorld();

	Slot& rSlot = Get<Slot>(rightSlot);
	Get<SlotItem>(rSlot.Data().slotItem).CalculateUIWorld();
	rSlot.CalculateUIWorld();

	Slot& cSlot = Get<Slot>(centerSlot);
	Get<SlotItem>(cSlot.Data().slotItem).CalculateUIWorld();
	cSlot.CalculateUIWorld();
}

void CarouselHotBar::ResetAnimation()
{
	elapsed = 0.0f;
	Animation();
}

void SlotItem::Reset()
{
	image.texture                                     = Get<ItemSystem>().GetInfo(EMPTY_ITEM_ID)._imageId;
	Get<TextObject>(objItemCount).Data().text.content = "";
}

CarouselHotBarData::CarouselHotBarData(
    GameObject _playerBag) :
    playerBag{ _playerBag }
{
}

ItemId ItemLane::GetSelectedItemId()
{
	ItemId selectedId = EMPTY_ITEM_ID;
	if (lane.empty() == false)
	{
		selectedId = lane[idx].id;
	}
	return selectedId;
}

void SlotItem::CalculateUIWorld()
{
	using namespace DirectX;
	transform.uiWorld = transform.uiLocal =
	    XMMatrixIdentity() * DirectX::XMMatrixScaling(transform.scale.x, transform.scale.y, 1.0f) *
	    DirectX::XMMatrixTranslation(transform.position.x, transform.position.y, 0.0f);
}
void Slot::CalculateUIWorld()
{
	using namespace DirectX;
	transform.uiWorld = transform.uiLocal =
	    XMMatrixIdentity() * DirectX::XMMatrixScaling(transform.scale.x, transform.scale.y, 1.0f) *
	    DirectX::XMMatrixTranslation(transform.position.x, transform.position.y, 0.0f);
}