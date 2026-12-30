#include "pch\pch.h"
#include "CarouselHotBar.h"
#include <Game/System/AbstructInputSystem.h>
#include <Base/Manager/AudioManager.h>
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
	    const int _a,
	    const int _b,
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
	void LerpTransform(
	    UITransform& _transform,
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
	void LerpTransform(
	    UITransform& _transform,
	    const Rect& _from,
	    const Rect& _to,
	    float _t)
	{
		Vec2 point          = Lerp(_from.begin, _to.begin, _t);
		Vec2 size           = Lerp(_from.size, _to.size, _t);
		_transform.position = point;
		_transform.scale    = size;
	};
}  // namespace

void CarouselHotBar::Start()
{
	rectClipBegin = { 1503.0f, 804.0f };
	rectClipEnd   = rectClipBegin + Vec2{ 347.0f, 181.0f };
	std::ifstream i("UI/Carousel.json");
	nlohmann::json j;
	i >> j;
	j = j["carousel"]["children"];

	// 真ん中のスロット
	{
		nlohmann::json center = j["center"]["children"];
		centerSlot            = GetScene().Instantiate<Slot>(slotTexture);
		SlotData& slotData    = Get<Slot>(centerSlot).Data();
		SetSlotLayout(center, slotData, centerSlotLayout);

		// ボタン
		centerSlotButton         = GetScene().Instantiate<ImageObject>("Image/UI/button_rt.png");
		ImageObjectData& btnData = Get<ImageObject>(centerSlotButton).Data();
		from_json_UITransform(center["button"], btnData.transform);
	}
	// 左のスロット
	{
		nlohmann::json left = j["left"]["children"];
		// leftSlot            = GetScene().Instantiate<Slot>(slotTexture2);
		leftSlot           = GetScene().Instantiate<Slot>(slotTexture);
		SlotData& slotData = Get<Slot>(leftSlot).Data();
		SetSlotLayout(left, slotData, leftSlotLayout);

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
		// rightSlot          = GetScene().Instantiate<Slot>(slotTexture3);
		SlotData& slotData = Get<Slot>(rightSlot).Data();
		SetSlotLayout(right, slotData, rightSlotLayout);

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

	{
		tmp4thSlot         = GetScene().Instantiate<Slot>(slotTexture);
		SlotData& slotData = Get<Slot>(tmp4thSlot).Data();
		slotData.slotItem  = GetScene().Instantiate<SlotItem>();
		// クリップ領域
		slotData.image.left    = rectClipBegin.x;
		slotData.image.top     = rectClipBegin.y;
		slotData.image.right   = rectClipEnd.x;
		slotData.image.bottom  = rectClipEnd.y;
		SlotItemData& itemData = Get<SlotItem>(slotData.slotItem).Data();
		itemData.image.left    = rectClipBegin.x;
		itemData.image.top     = rectClipBegin.y;
		itemData.image.right   = rectClipEnd.x;
		itemData.image.bottom  = rectClipEnd.y;
		itemData.objItemCount  = GetScene().Instantiate<TextObject>();
		FontLoadConfig config;
		config.textAlignment = DWRITE_TEXT_ALIGNMENT_CENTER;
		config.fontSize      = 24.0f;
		Resource<ResourceType::Font> font{ config };
		auto align                                          = font.Get().pTextFormat->GetTextAlignment();
		Get<TextObject>(slotData.slotItem).Data().text.font = font;
	}
	{
		// アニメーション用のスロット(左)
		hiddenLeftSlotLayout.stackCount.begin   = { 1457, 933 };
		hiddenLeftSlotLayout.stackCount.size    = { 33, 33 };
		hiddenLeftSlotLayout.item.begin         = { 1424, 901 };
		hiddenLeftSlotLayout.item.size          = { 64, 64 };
		hiddenLeftSlotLayout.slot.begin         = { 1411, 888 };
		hiddenLeftSlotLayout.slot.size          = { 90, 90 };
		hiddenLeftSlotLayout.stackCountFontSize = 24;
	}
	{
		// アニメーション用のスロット(左)
		hiddenRightSlotLayout.stackCount.begin   = { 1898, 933 };
		hiddenRightSlotLayout.stackCount.size    = { 33, 33 };
		hiddenRightSlotLayout.item.begin         = { 1867, 901 };
		hiddenRightSlotLayout.item.size          = { 64, 64 };
		hiddenRightSlotLayout.slot.begin         = { 1852, 888 };
		hiddenRightSlotLayout.slot.size          = { 90, 90 };
		hiddenRightSlotLayout.stackCountFontSize = 24;
	}
	FontLoadConfig config;
	config.textAlignment = DWRITE_TEXT_ALIGNMENT_CENTER;
	Resource<ResourceType::Font> font{ config };
	Get<TextObject>(Get<SlotItem>(Get<Slot>(tmp4thSlot).Data().slotItem).Data().objItemCount).Data().text.font = font;
}

void CarouselHotBar::Update()
{
	UpdateLaneFromPlayerBag();
	if ((elapsed / duration) >= 1.0f)
	{
		isAnimation = false;
		ResetAnimation();
	}
	UpdateUI();

	if (isAnimation)
	{
		elapsed += Get<DeltaTime>();
		Animation();
	}

	// スロットの回転
	Slot& lSlot = Get<Slot>(leftSlot);
	Get<SlotItem>(lSlot.Data().slotItem).CalculateUIWorld(rotate);
	lSlot.CalculateUIWorld(rotate);

	Slot& rSlot = Get<Slot>(rightSlot);
	Get<SlotItem>(rSlot.Data().slotItem).CalculateUIWorld(rotate);
	rSlot.CalculateUIWorld(rotate);

	Slot& cSlot = Get<Slot>(centerSlot);
	Get<SlotItem>(cSlot.Data().slotItem).CalculateUIWorld(rotate);
	cSlot.CalculateUIWorld(rotate);

	Slot& tmpSlot = Get<Slot>(tmp4thSlot);
	Get<SlotItem>(tmpSlot.Data().slotItem).CalculateUIWorld(rotate);
	tmpSlot.CalculateUIWorld(rotate);

	if (Get<InputSystem>().GetKey(KeyCode::M))
	{
		rotate.x -= 0.1f;
	}
	ImGui::Begin("slot");
	ImGui::Text(
	    "left x:%f,y:%f",
	    Get<Slot>(leftSlot).Data().transform.position.x,
	    Get<Slot>(leftSlot).Data().transform.position.y);
	ImGui::Text(
	    "center x:%f,y:%f",
	    Get<Slot>(centerSlot).Data().transform.position.x,
	    Get<Slot>(centerSlot).Data().transform.position.y);
	ImGui::Text(
	    "right x:%f,y:%f",
	    Get<Slot>(rightSlot).Data().transform.position.x,
	    Get<Slot>(rightSlot).Data().transform.position.y);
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
			dir         = 1;
			//  SEを再生
			Get<AudioManager>().Play(moveHotbarSlotSE);

			OnChangedSelectedItem();
		}
		if (Get<InputSystem>().GetKeyDown(KeyCode::O) || uiInput->IsMovedRightTab())
		{
			isAnimation = true;
			dir         = -1;
			//  SEを再生
			Get<AudioManager>().Play(moveHotbarSlotSE);
			OnChangedSelectedItem();
		}
		// レーン切り替え
		if (Get<InputSystem>().GetKeyDown(KeyCode::L) || Get<AbstructInputSystem>().GetPlayerInput()->IsMessageBegin())
		{
			isAnimation             = true;
			isChangeLane            = true;
			isAnimatingIncomingLane = false;
			OnChangedSelectedItem();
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
		Get<Slot>(leftSlot).SetActiveObject(false);

		// 右のスロット 非表示
		Get<Slot>(rightSlot).SetActiveObject(false);

		return;
	}
	// アイテム数が1
	else if (lane.lane.size() == 1)
	{
		// 真ん中スロット 表示
		ActiveSlot(lane, centerSlot, 0);

		// 左のスロット 非表示
		Get<Slot>(leftSlot).SetActiveObject(false);

		// 右のスロット 非表示
		Get<Slot>(rightSlot).SetActiveObject(false);
	}
	// アイテム数が2
	else if (lane.lane.size() == 2)
	{
		// 真ん中スロット 表示
		ActiveSlot(lane, centerSlot, 0);

		if (idx == 0)
		{
			// 左のスロット 非表示
			Get<Slot>(leftSlot).SetActiveObject(false);

			// 右のスロット 表示
			ActiveSlot(lane, rightSlot, 1);
		}
		if (idx == 1)
		{
			// 左のスロット 表示
			ActiveSlot(lane, leftSlot, -1);

			// 右のスロット 非表示
			Get<Slot>(rightSlot).SetActiveObject(false);
		}
	}
	// アイテム数が3以上
	else
	{
		// 真ん中、左、右のスロット 表示
		ActiveSlot(lane, centerSlot, 0);
		ActiveSlot(lane, leftSlot, -1);
		ActiveSlot(lane, rightSlot, 1);
		if (lane.lane.size() >= 4)
		{
			if (dir == 1)
			{
				ActiveSlot(lane, tmp4thSlot, -2);
			}
			else if (dir == -1)
			{
				ActiveSlot(lane, tmp4thSlot, 2);
			}
			// Get<TextObject>(Get<SlotItem>(Get<Slot>(tmp4thSlot).Data().slotItem).Data().objItemCount).SetActive(false);
			Get<TextObject>(Get<SlotItem>(Get<Slot>(tmp4thSlot).Data().slotItem).Data().objItemCount)
			    .Data()
			    .text.content = "";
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
	if (isAnimation)
	{
		return EMPTY_ITEM_ID;
	}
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
	Get<Slot>(_slot).SetActiveObject(true);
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

void CarouselHotBar::SetSlotLayout(
    const nlohmann::json& _json,
    SlotData& _slotData,
    SlotLayout& _slotLayout)
{
	from_json_UITransform(_json["slot"], _slotData.transform);
	// 座標とサイズ
	_slotLayout.slot.begin = _slotData.transform.position;
	_slotLayout.slot.size  = _slotData.transform.scale;
	// クリップ領域
	_slotData.image.left   = rectClipBegin.x;
	_slotData.image.top    = rectClipBegin.y;
	_slotData.image.right  = rectClipEnd.x;
	_slotData.image.bottom = rectClipEnd.y;

	_slotData.slotItem     = GetScene().Instantiate<SlotItem>();
	SlotItemData& itemData = Get<SlotItem>(_slotData.slotItem).Data();
	from_json_UITransform(_json["icon"], itemData.transform);
	itemData.transform.layerOrder = 5;
	_slotLayout.item.begin        = itemData.transform.position;
	_slotLayout.item.size         = itemData.transform.scale;
	// クリップ領域
	itemData.image.left   = rectClipBegin.x;
	itemData.image.top    = rectClipBegin.y;
	itemData.image.right  = rectClipEnd.x;
	itemData.image.bottom = rectClipEnd.y;

	// スタック数
	itemData.objItemCount                  = GetScene().Instantiate<TextObject>();
	TextObjectData& itemCountTextData      = Get<TextObject>(itemData.objItemCount).Data();
	itemCountTextData.transform.layerOrder = 6;
	from_json(_json["stack_count"], itemCountTextData);
	_slotLayout.stackCount.begin   = itemCountTextData.transform.position;
	_slotLayout.stackCount.size    = itemCountTextData.transform.scale;
	_slotLayout.stackCountFontSize = static_cast<int>(itemCountTextData.text.font.Get().pTextFormat->GetFontSize());
}

void CarouselHotBar::AnimationSlot(
    SlotData& _slotData,
    SlotLayout& _fromSlotLayout,
    SlotLayout& _toSlotLayout,
    float _progress)
{
	// スロット
	SlotLayout& a = _fromSlotLayout;
	SlotLayout& b = _toSlotLayout;
	LerpTransform(_slotData.transform, a.slot, b.slot, _progress);

	SlotItemData& itemData = Get<SlotItem>(_slotData.slotItem).Data();
	// アイテム画像
	LerpTransform(itemData.transform, a.item, b.item, _progress);

	TextObject& txtObj = Get<TextObject>(itemData.objItemCount);
	// スタック数
	LerpTransform(txtObj.Data().transform, a.stackCount, b.stackCount, _progress);

	// スタック数のフォントサイズ
	LerpFontSize(txtObj, a.stackCountFontSize, b.stackCountFontSize, _progress);
}

void CarouselHotBar::AnimationMoreThan4(
    float _progress)
{
	auto& lane = GetLane();
	if (_progress >= 1.0f)
	{
		// ResetAnimation();
		isAnimation = false;
		if (lane.lane.size() > 3)
		{
			if (dir == 1)
			{
				GameObject tmp = rightSlot;
				rightSlot      = tmp4thSlot;
				tmp4thSlot     = tmp;
			}
			else if (dir == -1)
			{
				GameObject tmp = leftSlot;
				leftSlot       = tmp4thSlot;
				tmp4thSlot     = tmp;
			}
		}
		return;
	}

	// 右方向
	// ・左スロット:   左→まんなか　
	// ・真ん中スロット まんなか→右
	// ・右スロット :   右→？
	if (dir == 1)
	{
		{
			// 左スロット
			SlotData& leftSlotData = Get<Slot>(leftSlot).Data();
			AnimationSlot(leftSlotData, leftSlotLayout, centerSlotLayout, _progress);
			Get<TextObject>(Get<SlotItem>(leftSlotData.slotItem).Data().objItemCount).SetActive(false);
		}
		{
			// 真ん中スロット
			SlotData& centerSlotData = Get<Slot>(centerSlot).Data();
			AnimationSlot(centerSlotData, centerSlotLayout, rightSlotLayout, _progress);
			Get<TextObject>(Get<SlotItem>(centerSlotData.slotItem).Data().objItemCount).SetActive(false);
		}
		{
			// 右スロット
			SlotData& rightSlotData = Get<Slot>(rightSlot).Data();
			AnimationSlot(rightSlotData, rightSlotLayout, hiddenRightSlotLayout, _progress);
			Get<TextObject>(Get<SlotItem>(rightSlotData.slotItem).Data().objItemCount).SetActive(false);
		}
		{
			// 矩形外から出てくるスロット
			SlotData& hiddenLeftSlotData = Get<Slot>(tmp4thSlot).Data();
			AnimationSlot(hiddenLeftSlotData, hiddenLeftSlotLayout, leftSlotLayout, _progress);
			Get<TextObject>(Get<SlotItem>(hiddenLeftSlotData.slotItem).Data().objItemCount).SetActive(false);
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
			AnimationSlot(centerSlotData, centerSlotLayout, leftSlotLayout, _progress);
			Get<TextObject>(Get<SlotItem>(centerSlotData.slotItem).Data().objItemCount).SetActive(false);
		}
		{
			// 右スロット
			SlotData& rightSlotData = Get<Slot>(rightSlot).Data();
			AnimationSlot(rightSlotData, rightSlotLayout, centerSlotLayout, _progress);
			Get<TextObject>(Get<SlotItem>(rightSlotData.slotItem).Data().objItemCount).SetActive(false);
		}
		{
			// 左スロット
			SlotData& leftSlotData = Get<Slot>(leftSlot).Data();
			AnimationSlot(leftSlotData, leftSlotLayout, hiddenLeftSlotLayout, _progress);
			Get<TextObject>(Get<SlotItem>(leftSlotData.slotItem).Data().objItemCount).SetActive(false);
		}
		{
			// 矩形外から出てくるスロット
			SlotData& hiddenRightSlotData = Get<Slot>(tmp4thSlot).Data();
			AnimationSlot(hiddenRightSlotData, hiddenRightSlotLayout, rightSlotLayout, _progress);
			Get<TextObject>(Get<SlotItem>(hiddenRightSlotData.slotItem).Data().objItemCount).SetActive(false);
		}
	}
}

void CarouselHotBar::AnimationOn3(
    float _progress)
{
	if (_progress >= 1.0f)
	{
		isAnimation = false;
		Get<Slot>(leftSlot).SetOrderLayer(baseLayerOrder);
		Get<Slot>(rightSlot).SetOrderLayer(baseLayerOrder);
		Get<Slot>(centerSlot).SetOrderLayer(baseLayerOrder);

		return;
	}
	// 右方向
	// ・左スロット:   左→真ん中
	// ・真ん中スロット 真ん中→右
	// ・右スロット :   右→左
	if (dir == 1)
	{
		{
			// 左スロット
			SlotData& leftSlotData = Get<Slot>(leftSlot).Data();
			AnimationSlot(leftSlotData, leftSlotLayout, centerSlotLayout, _progress);
			Get<Slot>(leftSlot).SetOrderLayer(baseLayerOrder + 1);
		}
		{
			// 真ん中スロット
			SlotData& centerSlotData = Get<Slot>(centerSlot).Data();
			AnimationSlot(centerSlotData, centerSlotLayout, rightSlotLayout, _progress);
			Get<Slot>(centerSlot).SetOrderLayer(baseLayerOrder + 1);
		}
		{
			// 右スロット
			SlotData& rightSlotData = Get<Slot>(rightSlot).Data();
			AnimationSlot(rightSlotData, rightSlotLayout, leftSlotLayout, _progress);
			Get<Slot>(rightSlot).SetOrderLayer(baseLayerOrder);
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
			AnimationSlot(centerSlotData, centerSlotLayout, leftSlotLayout, _progress);
			Get<Slot>(centerSlot).SetOrderLayer(baseLayerOrder + 1);
		}
		{
			// 右スロット
			SlotData& rightSlotData = Get<Slot>(rightSlot).Data();
			AnimationSlot(rightSlotData, rightSlotLayout, centerSlotLayout, _progress);
			Get<Slot>(rightSlot).SetOrderLayer(baseLayerOrder + 1);
		}
		{
			// 左スロット
			SlotData& leftSlotData = Get<Slot>(leftSlot).Data();
			AnimationSlot(leftSlotData, leftSlotLayout, rightSlotLayout, _progress);
			Get<Slot>(leftSlot).SetOrderLayer(baseLayerOrder);
		}
	}
}

void CarouselHotBar::AnimationOn2(
    float _progress)
{
	auto& lane = GetLane();
	int idx    = lane.idx;
	if (_progress >= 1.0f)
	{
		isAnimation = false;
		if (idx == 0)
		{
			GameObject tmp = leftSlot;
			leftSlot       = centerSlot;
			centerSlot     = tmp;

			tmp        = rightSlot;
			rightSlot  = centerSlot;
			centerSlot = tmp;
		}
		else if (idx == 1)
		{
			GameObject tmp = rightSlot;
			rightSlot      = centerSlot;
			centerSlot     = tmp;

			tmp        = leftSlot;
			leftSlot   = centerSlot;
			centerSlot = tmp;
		}
		return;
	}

	// 真ん中、右のスロットの場合
	if (idx == 0)
	{
		// 位置を左にずらす
		dir = -1;
		// 動きは三つの時と一緒
		AnimationOn3(_progress);
	}
	// 真ん中、左のスロットの場合
	else if (idx == 1)
	{
		// 位置を右にずらす
		dir = 1;
		// 動きは三つの時と一緒
		AnimationOn3(_progress);
	}
}
void CarouselHotBar::AnimationLane(
    float _progress)
{
	// レーン切り替え中はテキスト非表示
	Get<Slot>(leftSlot).GetTextObject().SetActive(false);
	Get<Slot>(centerSlot).GetTextObject().SetActive(false);
	Get<Slot>(rightSlot).GetTextObject().SetActive(false);
	// 新たなスロットに切り替え中
	if (isAnimatingIncomingLane)
	{
		// 切り替え完了
		if (_progress >= 1.0f)
		{
			// アニメーション終了
			isChangeLane            = false;
			isAnimation             = false;
			isAnimatingIncomingLane = false;
			elapsed                 = 0.0f;
			// テキストを表示
			Get<Slot>(leftSlot).GetTextObject().SetActive(true);
			Get<Slot>(centerSlot).GetTextObject().SetActive(true);
			Get<Slot>(rightSlot).GetTextObject().SetActive(true);
			OnChangedSelectedItem();
			return;
		}
		// 回転を更新
		float rotateDeg = Mathf::Lerp(incomingLaneStartAngleDeg, frontFacingAngleDeg, _progress);
		rotate.x        = DirectX::XMConvertToRadians(rotateDeg);
	}
	// 切り替え前のスロット回転
	else
	{
		// 切り替え完了
		if (_progress >= 1.0f)
		{
			isAnimatingIncomingLane = true;
			elapsed                 = 0.0f;
			ChangeLane();
			return;
		}
		float rotateDeg = Mathf::Lerp(frontFacingAngleDeg, outgoingLaneEndAngleDeg, _progress);
		rotate.x        = DirectX::XMConvertToRadians(rotateDeg);
	}
}
void CarouselHotBar::ChangeLane()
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
void CarouselHotBar::Animation()
{
	const float PROGRESS = elapsed / duration;
	auto& collection     = GetScene().RefGameObjectCollection();
	auto& lane           = GetLane();

	// レーン切り替え中
	if (isChangeLane)
	{
		AnimationLane(PROGRESS);
	}
	// 4つ以上
	else if (lane.lane.size() >= 4)
	{
		AnimationMoreThan4(PROGRESS);
	}
	// 3つ
	else if (lane.lane.size() == 3)
	{
		AnimationOn3(PROGRESS);
	}
	// 2つ
	else if (lane.lane.size() == 2)
	{
		AnimationOn2(PROGRESS);
	}
	// レーン一つ
	else
	{
		// アニメーション終了させる
		elapsed = duration;
	}
}

void CarouselHotBar::ResetAnimation()
{
	elapsed = 0.0f;
	Animation();
	MoveFocusImpl(dir);
	OnChangedSelectedItem();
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

void SlotItem::CalculateUIWorld(
    const Vec3& rotate)
{
	using namespace DirectX;
	image.rotateRad.x = rotate.x;
	image.rotateRad.y = rotate.y;
	image.rotateRad.z = rotate.z;
	transform.uiWorld = transform.uiLocal =
	    XMMatrixIdentity() * DirectX::XMMatrixScaling(transform.scale.x, transform.scale.y, 1.0f) *
	    DirectX::XMMatrixTranslation(transform.position.x, transform.position.y, 0.0f);
}
void Slot::CalculateUIWorld(
    const Vec3& rotate)
{
	using namespace DirectX;
	image.rotateRad.x = rotate.x;
	image.rotateRad.y = rotate.y;
	image.rotateRad.z = rotate.z;
	transform.uiWorld = transform.uiLocal =
	    XMMatrixIdentity() * DirectX::XMMatrixScaling(transform.scale.x, transform.scale.y, 1.0f) *
	    DirectX::XMMatrixTranslation(transform.position.x, transform.position.y, 0.0f);
}

void Slot::SetActiveObject(
    bool _isActive)
{
	SetActive(_isActive);
	if (_isActive == false)
	{
		Get<SlotItem>(slotItem).Reset();
	}
	SlotItemData& itemData = Get<SlotItem>(slotItem).Data();
	Get<SlotItem>(slotItem).SetActive(_isActive);
	Get<TextObject>(itemData.objItemCount).SetActive(_isActive);
}

void Slot::SetOrderLayer(
    int _order)
{
	transform.layerOrder                                               = _order;
	SlotItemData& itemData                                             = Get<SlotItem>(slotItem).Data();
	itemData.transform.layerOrder                                      = _order;
	Get<TextObject>(itemData.objItemCount).Data().transform.layerOrder = _order;
}

TextObject& Slot::GetTextObject()
{
	return Get<TextObject>(Get<SlotItem>(slotItem).Data().objItemCount);
}
