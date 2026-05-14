#pragma once

#include "UIBase.h"
#include "UIButton.h"
#include <vector>

class UIManager
{
private:
	std::vector<UIBase*> uiList;

public:
	UIManager& AddUI(UIBase* ui);
	void Clear();

	void Update();
	void Render(HDC hDC);

	void OnMouseMove(int x, int y);
	void OnLButtonDown(int x, int y);
	UIManager& OnLButtonUp(int x, int y);

	// 여러 타입의 변수를 받기 위해 템플릿으로 만듬
	// void (Owner::* handler)() 이 부분은 함수의 주소를 받아옴
	// 아래 부분이 가져온 함수를 호출함.
	// (owner->*handler)();
	template <typename Owner>
	UIManager& HandleClick(UIButton* button, Owner* owner, void (Owner::* handler)());

	template <typename Owner>
	bool TryHandleClick(UIButton* button, Owner* owner, void (Owner::* handler)());
};

template <typename Owner>
UIManager& UIManager::HandleClick(UIButton* button, Owner* owner, void (Owner::* handler)())
{
	TryHandleClick(button, owner, handler);
	return *this;
}

template <typename Owner>
bool UIManager::TryHandleClick(UIButton* button, Owner* owner, void (Owner::* handler)())
{
	if (button == nullptr || owner == nullptr || handler == nullptr || !button->ConsumeClick())
	{
		return false;
	}

	(owner->*handler)();
	return true;
}
