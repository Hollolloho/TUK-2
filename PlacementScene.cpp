#include "PlacementScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "Renderer.h"

PlacementScene::PlacementScene(SceneManager* manager, ResourceManager* resource)
	: sceneManager(manager), resourceManager(resource)
{
}

PlacementScene::~PlacementScene()
{
}

void PlacementScene::Enter(const RECT& rt)
{
	stage = sceneManager->GetStageState();

	if (stage == StageState::Mouse)
	{
		placementScene = resourceManager->GetImage(L"placementMouse.bg");
	}
	else if (stage == StageState::Command)
	{
		placementScene = resourceManager->GetImage(L"placementCommand.bg");
	}
	else if(stage == StageState::Xiao)
	{
		placementScene = resourceManager->GetImage(L"placementXiao.bg");
	}

	backGroundRt = rt;

	selectCharacter = resourceManager->GetImage(L"selectZone.bg");
	selectCharRt = { 138, 96, 880, 1485 };

	startButton = new UIButton;
	startButtonRt = { 692, 21, 1224, 100 };
	startButton->SetRect(startButtonRt);
	uiManager.AddUI(startButton);

	quitButton = new UIButton;
	quitButtonRt = { 902, 990, 1016, 1023 };
	quitButton->SetRect(quitButtonRt);
	uiManager.AddUI(quitButton);

	rollandButton = new UIButton;
	allyRt[0] = { 1394, 65, 1500, 296 };
	rollandButton->SetRect(allyRt[0]);
	uiManager.AddUI(rollandButton);

	secondAllyButton = new UIButton;
	allyRt[1] = { 1503, 65, 1600, 279 };
	secondAllyButton->SetRect(allyRt[1]);
	uiManager.AddUI(secondAllyButton);

	peatButton = new UIButton;
	enemyRt[0] = { 13, 70, 113 ,283 };
	peatButton->SetRect(enemyRt[0]);
	uiManager.AddUI(peatButton);

	reniButton = new UIButton;
	enemyRt[1] = { 117, 70 ,217, 273 };
	reniButton->SetRect(enemyRt[1]);
	uiManager.AddUI(reniButton);

	hammerButton = new UIButton;
	enemyRt[2] = { 225, 75, 320, 271 };
	hammerButton->SetRect(enemyRt[2]);
	uiManager.AddUI(hammerButton);

}

void PlacementScene::Finish()
{
	placementScene = nullptr;
	startButton = nullptr;
	quitButton = nullptr;
	rollandButton = nullptr;
	secondAllyButton = nullptr;
	peatButton = nullptr;
	reniButton = nullptr;
	hammerButton = nullptr;
}

void PlacementScene::Update(DeltaTime deltaTime)
{
	elapsedTime += deltaTime;

	t = duration / elapsedTime;

	if (t >= 1.0f)
	{
	   t = 1.0f;
	}


}

void PlacementScene::Render(HDC hDC)
{
	Renderer::DrawImage(hDC, placementScene, backGroundRt);

	if (allyOverlay == AllyOverlay::First)
	{
		RECT overlayRt = { 1394, 75, 1498, 269 };
		Renderer::DrawImageClip(hDC, selectCharacter, selectCharRt, overlayRt);
	}
	else if (allyOverlay == AllyOverlay::Second)
	{
		RECT overlayRt = { 1503, 81, 1600, 262 };
		Renderer::DrawImageClip(hDC, selectCharacter, selectCharRt, overlayRt);
	}

	//uiManager.Render(hDC);
}

void PlacementScene::OnMouseDown(int x, int y)
{
	uiManager.OnLButtonDown(x, y);
}

void PlacementScene::OnMouseMove(int x, int y)
{
	uiManager.OnMouseMove(x, y);
}

void PlacementScene::OnMouseUp(int x, int y)
{
	uiManager.OnLButtonUp(x, y);
	if (startButton != nullptr && startButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Battle);
		return;
	}
	if (quitButton != nullptr && quitButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Invitation);
		return;
	}

	if (rollandButton != nullptr && rollandButton->ConsumeClick())
	{
		allyOverlay = AllyOverlay::First;
		return;
	}
	else if (secondAllyButton != nullptr && secondAllyButton->ConsumeClick())
	{
		allyOverlay = AllyOverlay::Second;
		return;
	}
	
}
