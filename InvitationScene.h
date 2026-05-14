#pragma once

#include "Scene.h"
#include "UIManager.h"
#include "UIButton.h"

class SceneManager;
class ResourceManager;

enum class InvitationOverlay
{
	None,
	TargetSelect,
	ReceptionLevelSelect
};

class InvitationScene : public Scene
{
private:
	SceneManager* sceneManager = nullptr;

	UIButton* lobbyButton = nullptr;
	UIButton* libraryButton = nullptr;
	UIButton* invitationTargetButton = nullptr;
	UIButton* receptionLevelButton = nullptr;
	UIButton* bookSlotButtons[3]{};
	UIButton* sendInvitationButton = nullptr;
	InvitationOverlay currentOverlay = InvitationOverlay::None;

	ResourceManager* resourceManager = nullptr;
	UIManager uiManager;

	CImage* invitationBackground = nullptr;
	RECT backGroundRect;

	void ChangeToLobby();
	void ShowTargetSelectOverlay();
	void ShowReceptionLevelSelectOverlay();

public:
	InvitationScene(SceneManager* manager, ResourceManager* resource);
	~InvitationScene();

	void Enter(const RECT& clientRect)override;
	void Finish() override;
	void Update(DeltaTime deltaTime) override;
	void Render(HDC hDC) override;

	void OnMouseMove(int x, int y) override;
	void OnMouseDown(int x, int y) override;
	void OnMouseUp(int x, int y) override;
};

