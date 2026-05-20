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

	invitationBackground = resourceManager->GetImage(L"invitation.bg");
}

void InvitationScene::Finish()
{
	invitationBackground = nullptr;
}

void InvitationScene::Update(DeltaTime deltaTime)
{
	(void)deltaTime;
}

void InvitationScene::Render(HDC hDC)
{
	Renderer::DrawImage(hDC, invitationBackground, backGroundRect);
}

void InvitationScene::OnMouseMove(int x, int y)
{
	(void)x;
	(void)y;
}

void InvitationScene::OnMouseDown(int x, int y)
{
	(void)x;
	(void)y;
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
	(void)x;
	(void)y;
}
