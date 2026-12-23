#include "pch\pch.h"
#include "VirtualKeyboard.h"
#include "VirtualKeyboard/VirtualKeyboardCap.h"
#include <gemilib/UTF8.h>
#include "VirtualKeyboard/VirtualKeyboardCursor.h"
#include <Game/System/AbstructInputSystem.h>
#include <Game/Common/Canvas.h>

void VirtualKeyboard::Start()
{
	ChangeKeyboard(VirtualKeyboardInputType_Qwerty);

	objCursor = GetScene().Instantiate<VirtualKeyboardCursor>();
}

void VirtualKeyboard::Update()
{
	if (Get<InputSystem>().GetKeyDown(KeyCode::Alpha8))
	{
		ChangeKeyboard();
	}

	PadInputSystem& padInput = Get<AbstructInputSystem>().GetPadInputSystem();

	// padInput.GetLeftStickXY() + padInput.GetRightStickXY() + padInput.IsButtonTriggered(GameInputGamepadDPadDown)

	// if (pUIInput->)
}

void VirtualKeyboard::Draw()
{
	for (size_t i = 0; i < objCaps.size(); i++)
	{
		if (Get<UIRaycastTarget>(objCaps[i]).currentState != UIRaycastTargetState_Pressed)
		{
			continue;
		}
		Vec2 fromPosition{ Get<UITransform>(objCaps[i]).GetCenter() };
		for (int32_t linkTargetIndex : capsLinkIndices[i])
		{
			Vec2 toPosition = Get<UITransform>(objCaps[linkTargetIndex]).GetCenter();
			Get<Canvas>().DrawLine(fromPosition, toPosition, Color::FromWebCode(0x39AC00), UILayerOrder{}, 10.0f);
		}
	}
}

void VirtualKeyboard::ChangeKeyboard(
    const VirtualKeyboardInputType _type)
{
	for (const auto& obj : objCaps)
	{
		GetScene().Destroy(obj);
	}
	objCaps.clear();
	capsLinkIndices.clear();

	if (_type <= -1)
	{
		inputType++;
	}
	else
	{
		inputType = _type;
	}
	inputType %= VirtualKeyboardInputType_Max;

	Load(keyboardSvgs[inputType]);
}

void VirtualKeyboard::Load(
    const Resource<Svg>& _svg)
{
	ComPtr<ID2D1SvgDocument> doc = _svg.Get().document;

	ComPtr<ID2D1SvgElement> caps{};
	HRESULT hResult = doc->FindElementById(L"caps", &caps);
	if (FAILED(hResult))
	{
		VCU_ASSERT(false && "SVGにCapsIdが見つからなかった");
		return;
	}

	ComPtr<ID2D1SvgElement> child{};
	caps->GetFirstChild(&child);

	while (child)
	{
		std::array<wchar_t, 64> tagName{};
		child->GetTagName(tagName.data(), static_cast<UINT32>(tagName.size()));

		// ターゲットの矩形とフォントタグを探し出す
		ComPtr<ID2D1SvgElement> targetRect{};
		ComPtr<ID2D1SvgElement> targetFont{};
		ComPtr<ID2D1SvgElement> targetElement{};
		child->GetFirstChild(&targetElement);
		while (targetElement)
		{
			targetElement->GetTagName(tagName.data(), static_cast<UINT32>(tagName.size()));
			if (std::wstring_view{ tagName.data() } == L"rect")
			{
				targetRect = targetElement;  // rectターゲットが見つかった！
			}
			else if (std::wstring_view{ tagName.data() } == L"path")
			{
				targetFont = targetElement;  // pathターゲットが見つかった！
			}

			ComPtr<ID2D1SvgElement> nextTargetElement{};
			hResult = child->GetNextChild(targetElement.Get(), &nextTargetElement);
			if (FAILED(hResult))
			{
				break;
			}
			targetElement = nextTargetElement;
		}

		if (!targetRect || !targetFont)
		{
			VCU_ASSERT(false && "どちらかが揃っていないキーキャップ要素がある");
		}
		else  // ちゃんと両方そろっている
		{
			Vec2 position{};
			Vec2 size{};
			targetRect->GetAttributeValue(L"x", &position.x);
			targetRect->GetAttributeValue(L"y", &position.y);
			targetRect->GetAttributeValue(L"width", &size.x);
			targetRect->GetAttributeValue(L"height", &size.y);

			UINT32 length{};
			hResult = targetFont->GetAttributeValueLength(L"id", D2D1_SVG_ATTRIBUTE_STRING_TYPE_SVG, &length);
			// continue せず else に入れるか、次の child への移動を必ず通す
			if (SUCCEEDED(hResult) && length > 0)
			{
				std::wstring idWString(static_cast<size_t>(length) + 1, L'\0');
				hResult = targetFont->GetAttributeValue(
				    L"id",
				    D2D1_SVG_ATTRIBUTE_STRING_TYPE_SVG,
				    idWString.data(),
				    length + 1);
				if (SUCCEEDED(hResult))
				{
					idWString.resize(wcslen(idWString.c_str()));
					std::string id = gemilib::DecodeFigmaSvgIdToUTF8(idWString);
					objCaps.push_back(GetScene().Instantiate<VirtualKeyboardCap>(position, size, id));
				}
				else
				{
					VCU_ASSERT(false && "id取得に失敗");
				}
			}
			else
			{
				VCU_ASSERT(false && "id取得に失敗");
			}
		}

		ComPtr<ID2D1SvgElement> nextChild{};
		hResult = caps->GetNextChild(child.Get(), &nextChild);
		if (FAILED(hResult))
		{
			break;
		}
		child = nextChild;
	}

	// リンク生成
	capsLinkIndices.resize(objCaps.size());

	for (size_t i = 0; i < objCaps.size() - 1; i++)
	{
		Vec2 selfPosition = Get<UITransform>(objCaps[i]).position;
		for (size_t j = i + 1; j < objCaps.size(); j++)
		{
			Vec2 targetPosition = Get<UITransform>(objCaps[j]).position;

			if ((targetPosition - selfPosition).Length() > thresholdCanMoveDistance)
			{
				continue;
			}

			// 移動可能な範囲内なら互いにリンクさせる( *^-^)ρ(*╯^╰)
			capsLinkIndices[i].push_back(static_cast<int32_t>(j));
			capsLinkIndices[j].push_back(static_cast<int32_t>(i));
		}
	}
}
