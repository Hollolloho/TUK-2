#pragma once

#include "Common.h"
#include "Scene.h"
#include "UIButton.h"
#include "UIManager.h"

class SceneManager;
class ResourceManager;

enum class State
{
	None,
	FadeIn,
	Change,
	Select
};

class InvitationScene : public Scene
{
private:
	SceneManager* sceneManager = nullptr;
	ResourceManager* resourceManager = nullptr;

	CImage* invitationBackground = nullptr;
	CImage* overlayBackground = nullptr;
	CImage* changeOverlay = nullptr;

	RECT backGroundRect;

	UIButton* lobbyButton = nullptr;
	UIButton* libraryButton = nullptr;
	UIButton* selectBook = nullptr;
	UIButton* sentInvitation = nullptr;
	UIButton* selectEnemy[3]{ nullptr };

	RECT selectRt[3]{};
	
	RECT selectOverlaySrcRt{};
	RECT selectOverlayRt{};

	UIManager uiManager;

	State state = State::None;
	StageState stageState = StageState::None;
	int selectedIndex = -1;

	// 매 프레임 더해야 하는시간은 elapsedTime임

	float elapsedTime = 0.0f; // 현재까지 흐른 시간
	float duration = 0.8f;	// 총 애니메이션 진행 시간
	float t = 0.0f;	// 진행률 (0~1까지)
	BYTE alpha{};	// BYTE는 RGB 색상값을 다룰 때 사용함

public:
	InvitationScene(SceneManager* manager, ResourceManager* resource);
	~InvitationScene() override;

	void Enter(const RECT& clientRect)override;
	void Finish() override;
	void Update(DeltaTime deltaTime) override;
	void Render(HDC hDC) override;

	void OnMouseMove(int x, int y) override;
	void OnMouseDown(int x, int y) override;
	void OnMouseUp(int x, int y) override;
	void OnKeyDown(WPARAM key) override;

};

