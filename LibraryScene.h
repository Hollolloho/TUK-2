#pragma once
#include "Scene.h"
#include "UIManager.h"
#include "UIButton.h"

class ResourceManager;
class SceneManager;

class LibraryScene :public Scene {
	SceneManager* sceneManager = nullptr;
	ResourceManager* resourceManager = nullptr;

	UIManager uiManager;

	CImage* libraryBackGround = nullptr;

	UIButton* invitationButton = nullptr;
	UIButton* lobbyButton = nullptr;

	RECT backgroundRect{};

public:
	LibraryScene(SceneManager* manager, ResourceManager* resource);
	~LibraryScene();

	void Enter(const RECT& clientRect) override;
	void Finish()override;
	void Update(DeltaTime deltaTime)override;
	void Render(HDC hDC)override;

	void OnMouseMove(int x, int y) override;
	void OnMouseDown(int x, int y) override;
	void OnMouseUp(int x, int y) override;

	void ChangeToLobby();
	void ChangeToInvitation();
};