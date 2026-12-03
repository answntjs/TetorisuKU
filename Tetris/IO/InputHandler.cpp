#include "_InputHandler.h"
#include <algorithm>

void InputHandler::reset()
{
	pressedKeys_.fill(false);
	currKeys_.fill(false);
	repeatTriggered_.fill(false);
}

void InputHandler::update()
{
	pressedKeys_.fill(false);
	repeatTriggered_.fill(false);

	// A release can go to another window after switching away from the game.
	for (int vk = 0; vk < KeyCount; ++vk)
	{
		if (currKeys_[vk] && (GetAsyncKeyState(vk) & 0x8000) == 0)
		{
			currKeys_[vk] = false;
		}
	}

	std::array<INPUT_RECORD, 32> records{};
	DWORD pending = 0;
	if (!GetNumberOfConsoleInputEvents(inputHandle_, &pending))
	{
		reset();
		return;
	}

	while (pending > 0)
	{
		DWORD read = 0;
		const DWORD count = std::min(pending, static_cast<DWORD>(records.size()));
		if (!ReadConsoleInputW(inputHandle_, records.data(), count, &read) || read == 0)
		{
			break;
		}
		pending -= read;
		for (DWORD i = 0; i < read; ++i)
		{
			const auto& record = records[i];
			if (record.EventType == FOCUS_EVENT && !record.Event.FocusEvent.bSetFocus)
			{
				reset();
			}
			if (record.EventType != KEY_EVENT)
			{
				continue;
			}

			const auto& key = record.Event.KeyEvent;
			const auto vk = key.wVirtualKeyCode == VK_SHIFT
				? MapVirtualKeyW(key.wVirtualScanCode, MAPVK_VSC_TO_VK_EX)
				: key.wVirtualKeyCode;
			if (vk == 0 || vk >= KeyCount)
			{
				continue;
			}

			const bool down = key.bKeyDown != FALSE;
			pressedKeys_[vk] = pressedKeys_[vk] || (down && !currKeys_[vk]);
			repeatTriggered_[vk] = repeatTriggered_[vk] || down;
			currKeys_[vk] = down;
		}
	}
}

bool InputHandler::isKeyDown(int vk) const
{
	if (vk < 0 || vk >= KeyCount) return false;
	return currKeys_[vk];
}

bool InputHandler::isKeyPressed(int vk, bool allowRepeat) const
{
	if (vk < 0 || vk >= KeyCount) return false;
	return allowRepeat ? repeatTriggered_[vk] : pressedKeys_[vk];
}

bool InputHandler::isKeyRepeated(int vk) const
{
	if (vk < 0 || vk >= KeyCount) return false;
	return repeatTriggered_[vk];
}

bool InputHandler::isAnyKeyPressed() const
{
	for (int vk = 0x08; vk < KeyCount; ++vk)
	{
		if (vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_SHIFT ||
			vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL ||
			vk == VK_MENU || vk == VK_LMENU || vk == VK_RMENU)
		{
			continue;
		}
		if (pressedKeys_[vk])
		{
			return true;
		}
	}
	return false;
}
