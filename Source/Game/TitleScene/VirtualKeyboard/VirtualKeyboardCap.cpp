#include "pch\pch.h"
#include "VirtualKeyboardCap.h"
#include "VirtualKeyboardCapText.h"

void VirtualKeyboardCap::Start()
{
	objText = GetScene().Instantiate<VirtualKeyboardCapText>(transform.position, transform.scale, text);
}

void VirtualKeyboardCap::OnDestroy()
{
	GetScene().Destroy(objText);
}
