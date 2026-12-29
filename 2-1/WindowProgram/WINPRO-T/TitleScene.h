#pragma once

#include "Scene.h"
#include "UIButton.h"
#include "UIManager.h"
#include <vector>

class SceneManager;
class ResourceManager;

enum class TitleState
{
	None,
	NewGame,
	Quit
};

class TitleScene : public Scene
{
private:
	SceneManager* sceneManager = nullptr;
	ResourceManager* resourceManager = nullptr;
	CImage* titleBackground = nullptr;

	std::vector<CImage*> getGameFrame;
	int currentFrameIndex = 0;
	DeltaTime frameElapsedTime = 0.0f;

	UIButton* newGame = nullptr;
	UIButton* quitButton = nullptr;

	TitleState state = TitleState::None;

	UIManager uiManager;
	RECT backGroundRect;

	void StartAnimation(TitleState nextState);
	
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
