#include "InvitationScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "Renderer.h"

InvitationScene::InvitationScene(SceneManager* manager, ResourceManager* resource)
	: sceneManager(manager), resourceManager(resource)
{
}

InvitationScene::~InvitationScene()
{
}

void InvitationScene::Enter(const RECT& clientRect)
{
	backGroundRect = clientRect;
	state = ExpantState::None;
	selectedIndex = -1;
	elapsedTime = 0.0f;
	zoomT = 0.0f;

	invitationBackground = resourceManager->GetImage(L"invitation.bg");

	lobbyButton = new UIButton;
	RECT lobbyRt = { 0, 0, 360, 170 };
	lobbyButton->SetRect(lobbyRt);
	lobbyButton->SetText(L"로비");
	lobbyButton->SetVisible(true);
	uiManager.AddUI(lobbyButton);

	libraryButton = new UIButton;
	RECT libraryRt = { 22, 195, 230, 260 };
	libraryButton->SetRect(libraryRt);
	libraryButton->SetText(L"서고");
	libraryButton->SetVisible(true);
	uiManager.AddUI(libraryButton);
	
	selectEnemy[0] = new UIButton;
	selectRt[0] = {819, 192, 906, 269};
	zoomSrcRt[0] = {778, 160, 948, 300};
	zoomStartRt[0] = zoomSrcRt[0];
	zoomEndRt[0] = {720, 105, 1005, 340};
	selectEnemy[0]->SetRect(selectRt[0]);
	uiManager.AddUI(selectEnemy[0]);
	
	selectEnemy[1] = new UIButton;
	selectRt[1] = {829, 429, 897, 518};
	zoomSrcRt[1] = {788, 390, 938, 545};
	zoomStartRt[1] = zoomSrcRt[1];
	zoomEndRt[1] = {735, 330, 990, 595};
	selectEnemy[1]->SetRect(selectRt[1]);
	uiManager.AddUI(selectEnemy[1]);

	selectEnemy[2] = new UIButton;
	selectRt[2] = {829, 683, 898, 755};
	zoomSrcRt[2] = {788, 650, 938, 785};
	zoomStartRt[2] = zoomSrcRt[2];
	zoomEndRt[2] = {720, 105, 1005, 340};
	selectEnemy[2]->SetRect(selectRt[2]);
	uiManager.AddUI(selectEnemy[2]);
	
}

void InvitationScene::Finish()
{
	invitationBackground = nullptr;
	uiManager.Clear();
	lobbyButton = nullptr;
	libraryButton = nullptr;
	for (int i = 0; i < 3; ++i)
	{
		selectEnemy[i] = nullptr;
	}
	state = ExpantState::None;
	selectedIndex = -1;
	elapsedTime = 0.0f;
	zoomT = 0.0f;
}

void InvitationScene::Update(DeltaTime deltaTime)
{
	if (state != ExpantState::Expand)
		return;

	elapsedTime += deltaTime;
	zoomT = Clamp01(elapsedTime / duration);
}

float InvitationScene::EaseOutCubic(float t)
{
	float inv = 1.0f - t;
	return 1.0f - inv * inv * inv;
}

int InvitationScene::LerpInt(int start, int end, float t)
{
	return static_cast<int>(start + (end - start) * t);
}


RECT InvitationScene::LerpRect(const RECT& start, const RECT& end, float t)
{
	t = Clamp01(t);
	t = EaseOutCubic(t);

	RECT result;
	result.left = LerpInt(start.left, end.left, t);
	result.right = LerpInt(start.right, end.right, t);
	result.top = LerpInt(start.top, end.top, t);
	result.bottom = LerpInt(start.bottom, end.bottom, t);

	return result;
}

float InvitationScene::Clamp01(float t)
{
	if (t < 0.0f)
		return 0.0f;
	if (t > 1.0f)
		return 1.0f;

	return t;
}

void InvitationScene::Render(HDC hDC)
{
	Renderer::DrawImage(hDC, invitationBackground, backGroundRect);

	if (state == ExpantState::Expand && selectedIndex >= 0)
	{
		RECT currentDest = LerpRect(zoomStartRt[selectedIndex], zoomEndRt[selectedIndex], zoomT);
		Renderer::DrawImageClip(hDC, invitationBackground, zoomStartRt[selectedIndex], currentDest);
		return;
	}

}

void InvitationScene::OnMouseMove(int x, int y)
{
	if (state == ExpantState::Expand)
		return;

	uiManager.OnMouseMove(x, y);
}

void InvitationScene::OnMouseDown(int x, int y)
{
	if (state == ExpantState::Expand)
		return;

	uiManager.OnLButtonDown(x, y);
}

void InvitationScene::OnKeyDown(WPARAM key)
{
	if (key == VK_ESCAPE)
	{
		sceneManager->ChangeScene(SceneType::Lobby);
	}
}


void InvitationScene::OnMouseUp(int x, int y)
{
	if (state == ExpantState::Expand)
		return;

	uiManager.OnLButtonUp(x, y);

	if (lobbyButton != nullptr && lobbyButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Lobby);
		return;
	}
	if (libraryButton != nullptr && libraryButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Library);
		return;
	}
	for (int i = 0; i < 3; ++i)
	{
		if (selectEnemy[i] != nullptr && selectEnemy[i]->ConsumeClick())
		{
			selectedIndex = i;
			elapsedTime = 0.0f;
			zoomT = 0.0f;
			state = ExpantState::Expand;
			return;
		}
	}
}
