#pragma once

#include "Scene.h"
#include "UIManager.h"
#include "UIButton.h"

//전방 선언
class SceneManager;
class ResourceManager;

class LobbyScene : public Scene 
{
private:
	SceneManager* sceneManager = nullptr;
	ResourceManager* resourceManager = nullptr;

	UIManager uiManager;

	CImage* lobbyBackGround = nullptr;

	UIButton* invitationButton = nullptr;
	UIButton* libraryButton = nullptr;

	RECT backgroundRect{};

public:	
	LobbyScene(SceneManager* manager, ResourceManager* resource);
	~LobbyScene() override;

	void Enter(const RECT& clientRect) override;
	void Finish() override;
	
	void Update(DeltaTime deltaTime) override;
	void Render(HDC hDC) override;
	
	void OnMouseMove(int x, int y) override;
	void OnMouseDown(int x, int y) override;
	void OnMouseUp(int x, int y) override;
};
