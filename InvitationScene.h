#pragma once

#include "Scene.h"
#include "UIButton.h"
#include "UIManager.h"

class SceneManager;
class ResourceManager;

enum class ExpantState
{
	None,
	Expand
};


class InvitationScene : public Scene
{
private:
	SceneManager* sceneManager = nullptr;

	ResourceManager* resourceManager = nullptr;

	CImage* invitationBackground = nullptr;
	RECT backGroundRect;

	ExpantState state = ExpantState::None;
	int selectedIndex = -1;
	float elapsedTime = 0.0f;
	float duration = 0.6f;
	float zoomT = 0.0f;

	UIButton* lobbyButton = nullptr;
	UIButton* libraryButton = nullptr;
	UIButton* selectEnemy[3]{ nullptr };

	RECT selectRt[3]{};
	RECT zoomSrcRt[3]{};
	RECT zoomStartRt[3]{};
	RECT zoomEndRt[3]{};

	UIManager uiManager;
	
	float EaseOutCubic(float t);
	int LerpInt(int start, int end, float t);
	RECT LerpRect(const RECT& start, const RECT& end, float t);
	float Clamp01(float t);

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

