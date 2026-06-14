#include "LibraryScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "GameDataManager.h"
#include "PlayerData.h"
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
	lastClickedBookIndex = -1;
	lastBookClickTime = 0;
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
	lastClickedBookIndex = -1;
	lastBookClickTime = 0;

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
			DrawEquippedBookFrame(hDC, i);
		}
	}

	if (selectedBookIndex >= 0 &&
		selectedBookIndex < maxBook &&
		bookVisible[selectedBookIndex])
	{
		Renderer::DrawImage(hDC, skillPageImages[selectedBookIndex],skillPageDest);
	}

	DrawLoadoutStatus(hDC);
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

			const ULONGLONG clickTime = GetTickCount64();
			if (lastClickedBookIndex == i &&
				clickTime - lastBookClickTime <= GetDoubleClickTime())
			{
				ToggleBossBook(i);
				lastClickedBookIndex = -1;
				lastBookClickTime = 0;
			}
			else
			{
				lastClickedBookIndex = i;
				lastBookClickTime = clickTime;
			}
			return;
		}
	}
}

void LibraryScene::ToggleBossBook(int bookIndex)
{
	int librarianId = 0;
	int bossCorePageId = 0;
	if (bookIndex == 5)
	{
		librarianId = 2;
		bossCorePageId = 1102;
	}
	else if (bookIndex == 4)
	{
		librarianId = 5;
		bossCorePageId = 1101;
	}
	else
	{
		return;
	}

	PlayerData* playerData = sceneManager->GetPlayerData();
	GameDataManager* gameDataManager = sceneManager->GetGameDataManager();
	if (playerData == nullptr || gameDataManager == nullptr)
	{
		return;
	}

	CharacterData* librarian = playerData->GetCharacterById(librarianId);
	if (librarian == nullptr)
	{
		return;
	}

	const int nextCorePageId = librarian->corePage.id == bossCorePageId
		? 1 : bossCorePageId;
	CorePageData* nextCorePage = gameDataManager->GetCorePage(nextCorePageId);
	if (nextCorePage != nullptr)
	{
		librarian->corePage = *nextCorePage;
	}
}

bool LibraryScene::IsBookEquipped(int bookIndex) const
{
	const PlayerData* playerData = sceneManager->GetPlayerData();
	if (playerData == nullptr)
	{
		return false;
	}

	if (bookIndex == 5)
	{
		const CharacterData* sedric = playerData->GetCharacterById(2);
		return sedric != nullptr && sedric->corePage.id == 1102;
	}
	if (bookIndex == 4)
	{
		const CharacterData* maricha = playerData->GetCharacterById(5);
		return maricha != nullptr && maricha->corePage.id == 1101;
	}

	return false;
}

void LibraryScene::DrawEquippedBookFrame(HDC hDC, int bookIndex) const
{
	if (!IsBookEquipped(bookIndex))
	{
		return;
	}

	HPEN pen = CreatePen(PS_SOLID, 4, RGB(255, 210, 90));
	HPEN oldPen = static_cast<HPEN>(SelectObject(hDC, pen));
	HBRUSH oldBrush = static_cast<HBRUSH>(
		SelectObject(hDC, GetStockObject(HOLLOW_BRUSH)));
	Rectangle(
		hDC,
		bookDest[bookIndex].left - 3,
		bookDest[bookIndex].top - 3,
		bookDest[bookIndex].right + 3,
		bookDest[bookIndex].bottom + 3);
	SelectObject(hDC, oldBrush);
	SelectObject(hDC, oldPen);
	DeleteObject(pen);
}

void LibraryScene::DrawLoadoutStatus(HDC hDC) const
{
	const PlayerData* playerData = sceneManager->GetPlayerData();
	if (playerData == nullptr)
	{
		return;
	}

	const CharacterData* sedric = playerData->GetCharacterById(2);
	const CharacterData* maricha = playerData->GetCharacterById(5);
	const bool sedricUsesMiris =
		sedric != nullptr && sedric->corePage.id == 1102;
	const bool marichaUsesXiao =
		maricha != nullptr && maricha->corePage.id == 1101;

	const std::wstring status =
		L"더블클릭으로 변경\nSedric : " +
		std::wstring(sedricUsesMiris ? L"미리스의 책장" : L"총류의 층 지정사서 책장") +
		L"\nMaricha : " +
		std::wstring(marichaUsesXiao ? L"샤오의 책장" : L"총류의 층 지정사서 책장");

	RECT statusRt{ 1425, 780, 1845, 910 };
	const int oldBkMode = SetBkMode(hDC, TRANSPARENT);
	const COLORREF oldTextColor = SetTextColor(hDC, RGB(238, 205, 125));
	HFONT font = CreateFont(
		24, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
		HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Malgun Gothic");
	HFONT oldFont = static_cast<HFONT>(SelectObject(hDC, font));
	DrawText(
		hDC,
		status.c_str(),
		-1,
		&statusRt,
		DT_LEFT | DT_TOP | DT_WORDBREAK);
	SelectObject(hDC, oldFont);
	DeleteObject(font);
	SetTextColor(hDC, oldTextColor);
	SetBkMode(hDC, oldBkMode);
}

