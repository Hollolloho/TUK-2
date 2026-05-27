#include "ResourceManager.h"

ResourceManager::ResourceManager()
{

}

ResourceManager::~ResourceManager()
{
	ResourceManager::Clear();
}

bool ResourceManager::LoadPng(const std::wstring& key, const std::wstring& path)
{
	auto iter = imageMap.find(key);
	if (iter != imageMap.end())
	{
		if (iter->second != nullptr)
		{
			iter->second->Destroy();
			delete iter->second;
		}
		imageMap.erase(iter);
	}

	// 빈 CImage 객체를 힙 메모리에 만든다.
	// 함수가 끝나도 사라지지 않게 new로 만든다.
	CImage* image = new CImage();

	// path = 경로
	// 경로에 있는 파일을 로드해서 가져옴
	// 이때 c_str()을 쓰는 이유는 형식이 wstring이기 때문에
	HRESULT hr = image->Load(path.c_str());

	// Load 검사
	// 실패했으면 이미지를 지우고 false 반환
	if (FAILED(hr))
	{
		delete image;
		return false;
	}
	

	imageMap[key] = image;
	return true;
}

CImage* ResourceManager::GetImage(const std::wstring& key)
{
	// key와 같은 이름표를 찾고 그 위치를 iter에 저장하라
	// auto : imageMap.find(key)의 결과 타입을 컴파일러가 정해라
	auto iter = imageMap.find(key);

	// end는 끝이 아닌 못찾았다를 의미하는 위치
	// 찾지 못했으니 nullptr을 반환한다.
	if (iter == imageMap.end())
	{
		return nullptr;
	}

	// iter에는 first(지정한 이름), second(그 이름의 주소) 가 있다
	// 필요한건 주소이니 iter->second를 반환한다.
	return iter->second;
}

void ResourceManager::LoadAll()
{
	// 앞에는 key, 뒤에는 로컬에서 가져올 주소
	LoadPng(L"title.bg", L"test\\TitleBackground.png");
	if (!LoadPng(L"lobby.bg", L"test\\Lobby.png"))
	{
		LoadPng(L"lobby.bg", L"test\\TitleBackground.png");
	}
	if (!LoadPng(L"battle.bg", L"test\\KetherMap.png"))
	{
		LoadPng(L"battle.bg", L"test\\TitleBackground.png");
	}
	LoadPng(L"pete.standing", L"test\\Pete\\Pete_Standing.png");
	LoadPng(L"pete.move", L"test\\Pete\\Pete_Move.png");
	LoadPng(L"pete.slash", L"test\\Pete\\Pete_Slash.png");
	LoadPng(L"pete.penetrate", L"test\\Pete\\Pete_Penetrate.png");
	LoadPng(L"pete.hit", L"test\\Pete\\Pete_Hit.png");
	LoadPng(L"pete.guard", L"test\\Pete\\Pete_Guard.png");
	LoadPng(L"pete.evade", L"test\\Pete\\Pete_Evade.png");
	LoadPng(L"pete.damaged", L"test\\Pete\\Pete_Damaged.png");
	LoadPng(L"lenny.standing", L"test\\Lenny\\Lenny_Standing.png");
	LoadPng(L"lenny.move", L"test\\Lenny\\Lenny_Move.png");
	LoadPng(L"lenny.slash", L"test\\Lenny\\Lenny_Slash.png");
	LoadPng(L"lenny.penetrate", L"test\\Lenny\\Lenny_Penetrate.png");
	LoadPng(L"lenny.hit", L"test\\Lenny\\Lenny_Hit.png");
	LoadPng(L"lenny.guard", L"test\\Lenny\\Lenny_Guard.png");
	LoadPng(L"lenny.evade", L"test\\Lenny\\Lenny_Evade.png");
	LoadPng(L"lenny.damaged", L"test\\Lenny\\Lenny_Damaged.png");
	LoadPng(L"mangchi.standing", L"test\\Mangchi\\MangChi_Standing.png");
	LoadPng(L"mangchi.move", L"test\\Mangchi\\MangChi_Move.png");
	LoadPng(L"mangchi.slash", L"test\\Mangchi\\MangChi_Slash.png");
	LoadPng(L"mangchi.penetrate", L"test\\Mangchi\\MangChi_Penetrate.png");
	LoadPng(L"mangchi.hit", L"test\\Mangchi\\MangChi_Hit.png");
	LoadPng(L"mangchi.guard", L"test\\Mangchi\\MangChi_Guard.png");
	LoadPng(L"mangchi.evade", L"test\\Mangchi\\MangChi_Evade.png");
	LoadPng(L"mangchi.damaged", L"test\\Mangchi\\MangChi_Damaged.png");
	LoadPng(L"roland.standing", L"test\\Roland\\Roland_Standing.png");
	LoadPng(L"roland.move", L"test\\Roland\\Roland_Move.png");
	LoadPng(L"roland.slash", L"test\\Roland\\Roland_Slash.png");
	LoadPng(L"roland.penetrate", L"test\\Roland\\Roland_Penetrate.png");
	LoadPng(L"roland.hit", L"test\\Roland\\Roland_Hit.png");
	LoadPng(L"roland.guard", L"test\\Roland\\Roland_Guard.png");
	LoadPng(L"roland.evade", L"test\\Roland\\Roland_Evade.png");
	LoadPng(L"roland.damaged", L"test\\Roland\\Roland_Damaged.png");
	LoadPng(L"ui.card", L"test\\Card.png");
	LoadPng(L"ui.dice", L"test\\dice.png");
	LoadPng(L"ui.cursor.default", L"test\\MouseCursor1.png");
	LoadPng(L"ui.cursor.click", L"test\\MouseCursor3.png");
	LoadPng(L"icon.slash", L"test\\slash.png");
	LoadPng(L"icon.penetrate", L"test\\penetrate.png");
	LoadPng(L"icon.hit", L"test\\hit.png");
	LoadPng(L"icon.guard", L"test\\guard.png");
	LoadPng(L"icon.evade", L"test\\evade.png");
	if (!LoadPng(L"invitation.bg", L"test\\InvitationBackground.png"))
	{
		LoadPng(L"invitation.bg", L"test\\TitleBackground.png");
	}
	if (!LoadPng(L"library.bg", L"test\\LibraryBackground.png"))
	{
		LoadPng(L"library.bg", L"test\\TitleBackground.png");
	}

}

void ResourceManager::Clear()
{
	// auto& pair : imageMap
	// imageMap에 있는 이미지들을 하나씩 꺼내서 반복한다.
	for (auto& pair : imageMap)
	{
		// pair에는first와 second가 있음
		// first에는 지정한 이름이, second에는 CImage* 형태의 주소값이 들어있다.
		if (pair.second != nullptr)
		{
			//Destroy() -> CImage안에 들어있는 이미지 리소스를 해제하는 코드
			//내부에 있는 이미지 핸들, 비트맵 리소스 등 내부 이미지 정리하는 코드임
			pair.second->Destroy();

			// new로 만든 객체 삭제
			delete pair.second;
		}
	}

	//map 안에 있는 모든 목록을 지움
	imageMap.clear();
}
