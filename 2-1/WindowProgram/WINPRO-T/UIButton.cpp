#include "UIButton.h"

UIButton::UIButton()
{
	state = ButtonState::Normal;
}

void UIButton::SetText(const std::wstring& text)
{
	this->text = text;
}

const std::wstring& UIButton::GetText() const
{
	return text;
}

void UIButton::Render(HDC hDC)
{
	if (!visible)
		return;
}


ButtonState UIButton::GetState() const
{
	return state;
}

void UIButton::OnMouseMove(int x, int y)
{
	if (!enabled)
	{
		state = ButtonState::Disabled;
		return;
	}

	if (IsInside(x, y))
	{
		state = ButtonState::Hover;
	}
	else
	{
		state = ButtonState::Normal;
	}
}

void UIButton::OnLButtonDown(int x, int y)
{
	if (!enabled)
		return;

	if (IsInside(x, y))
	{
		pressed = true;
		state = ButtonState::Pressed;
	}
}

void UIButton::OnLButtonUp(int x, int y)
{
	if (!enabled)
		return;

	if (pressed && IsInside(x, y))
	{
		clicked = true;
		state = ButtonState::Hover;
	}
	else
	{
		state = ButtonState::Normal;
	}
	pressed = false;
}

bool UIButton::ConsumeClick()
{
	if (clicked)
	{
		clicked = false;
		return true;
	}
	return false;
}