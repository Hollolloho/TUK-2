#pragma once

#include "Scene.h"
#include "UIButton.h"
#include "UIManager.h"

//전방 선언
class SceneManager;
class ResourceManager;

class LobbyScene : public Scene 
{
private:
	SceneManager* sceneManager = nullptr;
	ResourceManager* resourceManager = nullptr;

	CImage* lobbyBackGround = nullptr;

	UIButton* invitationButton= nullptr;
	UIButton* bookButton = nullptr;
	UIButton* libraryButton = nullptr;

	UIManager uiManager;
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
