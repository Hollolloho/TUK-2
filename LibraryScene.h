#pragma once
#include "Scene.h"
#include "UIButton.h"
#include "UIManager.h"

class ResourceManager;
class SceneManager;
struct CharacterData;

const int maxBook = 9;

class LibraryScene :public Scene {
	SceneManager* sceneManager = nullptr;
	ResourceManager* resourceManager = nullptr;

	CImage* libraryBackGround = nullptr;
	CImage* baseBook = nullptr;
	CImage* peteBook = nullptr;
	CImage* gumjiBook = nullptr;
	CImage* mirisBook = nullptr;
	CImage* XiaoBook = nullptr;
	CImage* blackSilenceBook = nullptr;

	CImage* baseSkillPage = nullptr;
	CImage* peteSkillPage = nullptr;
	CImage* gumjiSkillPage = nullptr;
	CImage* mirisSkillPage = nullptr;
	CImage* XiaoSkillPage = nullptr;
	CImage* blackSilenceSkillPage = nullptr;


	UIButton* lobbyButton = nullptr;
	UIButton* invitationButton = nullptr;

	UIManager uiManager;

	RECT backgroundRect{};

	RECT selectBookRt[maxBook]{};
	RECT skillPageRt{ 352, 0, 1920, 1080 };
	RECT skillPageDest{ 935, 116, 1875, 977 };
	RECT bookSrc[maxBook]{
		{ 77, 62, 990, 1361 },
		{ 78, 54, 1015, 1387 },
		{ 79, 42, 998, 1349 },
		{ 76, 62, 967, 1331 },
		{ 56, 30, 1017, 1397 },
		{ 46, 8, 1005, 1373 }
	};
	RECT bookDest[maxBook]{
		{ 410, 193, 536, 372 },
		{ 575, 193, 701, 372 },
		{ 740, 193, 866, 372 },
		{ 410, 469, 536, 648 },
		{ 575, 469, 701, 648 },
		{ 740, 469, 866, 648 },
		{ 410, 745, 536, 924 },
		{ 575, 745, 701, 924 },
		{ 740, 745, 866, 924 }
	};
	UIButton* selectBook[maxBook]{};
	CImage* bookImages[maxBook]{};
	CImage* skillPageImages[maxBook]{};
	bool bookVisible[maxBook]{
		true, true, true,
		true, true, true,
		false, false, false
	};
	int selectedBookIndex = -1;
	int lastClickedBookIndex = -1;
	ULONGLONG lastBookClickTime = 0;

	void ToggleBossBook(int bookIndex);
	bool IsBookEquipped(int bookIndex) const;
	void DrawEquippedBookFrame(HDC hDC, int bookIndex) const;
	void DrawLoadoutStatus(HDC hDC) const;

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
};
