#pragma once

#include "Scene.h"
#include "UIButton.h"
#include "UIManager.h"

class SceneManager;
class ResourceManager;

class TitleScene : public Scene
{
private:
	SceneManager* sceneManager = nullptr;
	ResourceManager* resourceManager = nullptr;
	CImage* titleBackground = nullptr;
	UIButton* newGame = nullptr;
	UIManager uiManager;
	RECT backGroundRect;
	
public:
	TitleScene(SceneManager* manager, ResourceManager* resource);
	~TitleScene() override;

	void Enter(const RECT& clientRect) override;
	void Finish() override;
	void Update(DeltaTime deltaTime) override;
	void Render(HDC hDC) override;

	void OnMouseMove(int x, int y) override;
	void OnMouseDown(int x, int y) override;
	void OnMouseUp(int x, int y) override;
};
