#include "LibraryScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "Renderer.h"

LibraryScene::LibraryScene(SceneManager* manager, ResourceManager* resource)
	: sceneManager(manager), resourceManager(resource)
{
}

LibraryScene::~LibraryScene()
{
}

void LibraryScene::Enter(const RECT& clientRect)
{
	backgroundRect = clientRect;

	libraryBackGround = resourceManager->GetImage(L"library.bg");
	baseBook = resourceManager->GetImage(L"baseBook.bg");
	peteBook = resourceManager->GetImage(L"peteBook.bg");
	gumjiBook = resourceManager->GetImage(L"gumjiBook.bg");
	mirisBook = resourceManager->GetImage(L"mirisBook.bg");
	XiaoBook = resourceManager->GetImage(L"xiaoBook.bg");
	blackSilenceBook = resourceManager->GetImage(L"blackSilenceBook.bg");
	baseSkillPage = resourceManager->GetImage(L"baseSkillPage.bg");
	peteSkillPage = resourceManager->GetImage(L"peteSkillPage.bg");
	gumjiSkillPage = resourceManager->GetImage(L"gumjiSkillPage.bg");
	mirisSkillPage = resourceManager->GetImage(L"mirisSkillPage.bg");
	XiaoSkillPage = resourceManager->GetImage(L"xiaoSkillPage.bg");
	blackSilenceSkillPage = resourceManager->GetImage(L"silenceSkillPage.bg");

	bookImages[0] = baseBook;
	bookImages[1] = peteBook;
	bookImages[2] = gumjiBook;
	bookImages[3] = blackSilenceBook;
	bookImages[4] = XiaoBook;
	bookImages[5] = mirisBook;

	skillPageImages[0] = baseSkillPage;
	skillPageImages[1] = peteSkillPage;
	skillPageImages[2] = gumjiSkillPage;
	skillPageImages[3] = blackSilenceSkillPage;
	skillPageImages[4] = XiaoSkillPage;
	skillPageImages[5] = mirisSkillPage;

	lobbyButton = new UIButton;
	RECT lobbyRt = { 20, 195, 203, 261 };
	lobbyButton->SetRect(lobbyRt);
	lobbyButton->SetText(L"로비");
	lobbyButton->SetVisible(true);
	uiManager.AddUI(lobbyButton);

	invitationButton = new UIButton;
	RECT invitationRt = { 17, 325, 206, 395 };
	invitationButton->SetRect(invitationRt);
	invitationButton->SetText(L"초대장");
	invitationButton->SetVisible(true);
	uiManager.AddUI(invitationButton);

	selectBookRt[0] = { 412, 176, 537, 385 };
	selectBookRt[1] = { 583, 188, 710, 401 };
	selectBookRt[2] = { 752, 201, 871, 405 };
	selectBookRt[3] = { 388, 459, 528, 673 };
	selectBookRt[4] = { 565, 465, 694, 669 };
	selectBookRt[5] = { 737, 467, 861, 669 };
	selectBookRt[6] = { 399, 745, 532, 952 };
	selectBookRt[7] = { 566, 740, 693, 947 };
	selectBookRt[8] = { 733, 734, 856, 930 };

	for (int i = 0; i < maxBook; ++i) {
		selectBook[i] = new UIButton;
		selectBook[i]->SetRect(selectBookRt[i]);
		selectBook[i]->SetVisible(bookVisible[i]);
		selectBook[i]->SetEnabled(bookVisible[i]);
		uiManager.AddUI(selectBook[i]);
	}

	selectedBookIndex = -1;
}

void LibraryScene::Finish()
{
	libraryBackGround = nullptr;
	baseBook = nullptr;
	peteBook = nullptr;
	gumjiBook = nullptr;
	mirisBook = nullptr;
	XiaoBook = nullptr;
	blackSilenceBook = nullptr;
	baseSkillPage = nullptr;
	peteSkillPage = nullptr;
	gumjiSkillPage = nullptr;
	mirisSkillPage = nullptr;
	XiaoSkillPage = nullptr;
	blackSilenceSkillPage = nullptr;
	selectedBookIndex = -1;

	for (int i = 0; i < maxBook; ++i)
	{
		bookImages[i] = nullptr;
		skillPageImages[i] = nullptr;
		selectBook[i] = nullptr;
	}

	uiManager.Clear();
	lobbyButton = nullptr;
	invitationButton = nullptr;
	
}

void LibraryScene::Update(DeltaTime deltaTime)
{
	(void)deltaTime;

	for (int i = 0; i < maxBook; ++i)
	{
		if (selectBook[i] != nullptr)
		{
			selectBook[i]->SetVisible(bookVisible[i]);
			selectBook[i]->SetEnabled(bookVisible[i]);
		}
	}

	if (selectedBookIndex >= 0 &&
		selectedBookIndex < maxBook &&
		!bookVisible[selectedBookIndex])
	{
		selectedBookIndex = -1;
	}
}

void LibraryScene::Render(HDC hDC)
{
	Renderer::DrawImage(hDC, libraryBackGround, backgroundRect);

	for (int i = 0; i < maxBook; ++i)
	{
		if (bookVisible[i] && bookImages[i] != nullptr)
		{
			Renderer::DrawImageClip(
				hDC,
				bookImages[i],
				bookSrc[i],
				bookDest[i]
			);
		}
	}

	if (selectedBookIndex >= 0 &&
		selectedBookIndex < maxBook &&
		bookVisible[selectedBookIndex])
	{
		Renderer::DrawImage(hDC, skillPageImages[selectedBookIndex],skillPageDest);
	}
}

void LibraryScene::OnMouseDown(int x, int y)
{
	uiManager.OnLButtonDown(x, y);
}

void LibraryScene::OnMouseMove(int x, int y)
{
	uiManager.OnMouseMove(x, y);
}

void LibraryScene::OnMouseUp(int x, int y)
{
	uiManager.OnLButtonUp(x, y);

	if (lobbyButton != nullptr && lobbyButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Lobby);
		return;
	}
	if (invitationButton != nullptr && invitationButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Invitation);
		return;
	}

	for (int i = 0; i < maxBook; ++i) {
		if (bookVisible[i] &&
			selectBook[i] != nullptr &&
			selectBook[i]->ConsumeClick())
		{
			selectedBookIndex = i;
			return;
		}
	}
}

