#pragma once

#include "Scene.h"

class SceneManager;
class ResourceManager;

class InvitationScene : public Scene
{
private:
	SceneManager* sceneManager = nullptr;

	ResourceManager* resourceManager = nullptr;

	CImage* invitationBackground = nullptr;
	RECT backGroundRect;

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

