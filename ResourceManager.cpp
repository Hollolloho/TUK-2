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

	//타이틀 로드
	LoadPng(L"title.bg", L"image\\Title\\TitleBackground.png");

	//새 게임 애니메이션
	LoadPng(L"startGame1.bg", L"image\\Title\\StartGame\\frame_001.png");
	LoadPng(L"startGame2.bg", L"image\\Title\\StartGame\\frame_002.png");
	LoadPng(L"startGame3.bg", L"image\\Title\\StartGame\\frame_003.png");
	LoadPng(L"startGame4.bg", L"image\\Title\\StartGame\\frame_004.png");
	LoadPng(L"startGame5.bg", L"image\\Title\\StartGame\\frame_005.png");
	LoadPng(L"startGame6.bg", L"image\\Title\\StartGame\\frame_006.png");
	LoadPng(L"startGame7.bg", L"image\\Title\\StartGame\\frame_007.png");
	LoadPng(L"startGame8.bg", L"image\\Title\\StartGame\\frame_008.png");

	//나가기 애니메이션
	LoadPng(L"quitGame1.bg", L"image\\Title\\Exit\\frame_001.png");
	LoadPng(L"quitGame2.bg", L"image\\Title\\Exit\\frame_002.png");
	LoadPng(L"quitGame3.bg", L"image\\Title\\Exit\\frame_003.png");
	LoadPng(L"quitGame4.bg", L"image\\Title\\Exit\\frame_004.png");
	LoadPng(L"quitGame5.bg", L"image\\Title\\Exit\\frame_005.png");
	LoadPng(L"quitGame6.bg", L"image\\Title\\Exit\\frame_006.png");
	LoadPng(L"quitGame7.bg", L"image\\Title\\Exit\\frame_007.png");
	LoadPng(L"quitGame8.bg", L"image\\Title\\Exit\\frame_008.png");
	
	// 로비 로드
	LoadPng(L"lobby.bg", L"image\\Lobby\\lobbyBackGround.png");

	// 초대장 로드
	LoadPng(L"invitation.bg", L"image\\Invitation\\invitationBackGround.png");
	LoadPng(L"selectOverlay1.bg", L"image\\Invitation\\selectOverlay1.png");
	LoadPng(L"selectOverlay2.bg", L"image\\Invitation\\selectOverlay2.png");
	LoadPng(L"selectOverlay3.bg", L"image\\Invitation\\selectOverlay3.png");

	// 도서관 로드
	LoadPng(L"library.bg", L"image\\Library\\library.png");
	LoadPng(L"baseBook.bg", L"image\\Library\\baseBook.png");
	LoadPng(L"peteBook.bg", L"image\\Library\\peteBook.png");
	LoadPng(L"gumjiBook.bg", L"image\\Library\\gumjiBook.png");
	LoadPng(L"mirisBook.bg", L"image\\Library\\MirisBook.png");
	LoadPng(L"xiaoBook.bg", L"image\\Library\\XiaoBook.png");
	LoadPng(L"blackSilenceBook.bg", L"image\\Library\\blackSilence.png");
	LoadPng(L"baseSkillPage.bg", L"image\\Library\\baseSkillPage.png");
	LoadPng(L"peteSkillPage.bg", L"image\\Library\\peteSkillPage.png");
	LoadPng(L"gumjiSkillPage.bg", L"image\\Library\\gumjiSkillPage.png");
	LoadPng(L"mirisSkillPage.bg", L"image\\Library\\mirisSkillPage.png");
	LoadPng(L"xiaoSkillPage.bg", L"image\\Library\\xiaoSkillPage.png");
	LoadPng(L"silenceSkillPage.bg", L"image\\Library\\blackSilenceSkillPage.png");


	// 설정 화면
	LoadPng(L"setting.scene", L"image\\Setting\\SettingScene.png");
	LoadPng(L"setting.sound", L"image\\Setting\\SoundSetting.png");

	// 쥐
	LoadPng(L"placementMouse.bg", L"image\\placement\\Mouse\\placementMouse.png");
	LoadPng(L"LennyOverlay.bg", L"image\\placement\\Mouse\\leftOverlayLenny.png");
	LoadPng(L"MangchiOverlay.bg", L"image\\placement\\Mouse\\leftOverlayMangchi.png");

	//검지 수행자
	LoadPng(L"placementCommand.bg", L"image\\placement\\Gumji\\placeMent_Gumji.png");
	LoadPng(L"GumjiSecond.bg", L"image\\placement\\Gumji\\GumjiSecond.png");
	LoadPng(L"GumjiThird.bg", L"image\\placement\\Gumji\\GumjiThird.png");
	LoadPng(L"GumjiFour.bg", L"image\\placement\\Gumji\\GumjiFour.png");
	LoadPng(L"Rolland.bg", L"image\\placement\\Gumji\\Rolland.png");
	LoadPng(L"Eden_Gumji.bg", L"image\\placement\\Gumji\\Eden_Gumji.png");
	LoadPng(L"Maxim_Gumji.bg", L"image\\placement\\Gumji\\Maxim_Gumji.png");
	LoadPng(L"Sedric_Gumji.bg", L"image\\placement\\Gumji\\Sedric_Gumji.png");
	LoadPng(L"SedricMirisGumji.base", L"image\\placement\\Gumji\\SedricMiris\\SedricMiris.png");
	LoadPng(L"SedricMirisGumji.Eden", L"image\\placement\\Gumji\\SedricMiris\\SedricMiris_Eden.png");
	LoadPng(L"SedricMirisGumji.Maxim", L"image\\placement\\Gumji\\SedricMiris\\SedricMiris_Maxim.png");
	LoadPng(L"SedricMirisGumji.Rolland", L"image\\placement\\Gumji\\SedricMiris\\SedricMiris_Rolland.png");

	//샤오
	LoadPng(L"placementXiao.bg", L"image\\placement\\Xiao\\placementXiao_base.png");
	LoadPng(L"Eden_Xiao.bg", L"image\\placement\\Xiao\\Eden_Xiao.png");
	LoadPng(L"Maricha_Xiao.bg", L"image\\placement\\Xiao\\Maricha_Xiao.png");
	LoadPng(L"Maxim_Xiao.bg", L"image\\placement\\Xiao\\Maxim_Xiao.png");
	LoadPng(L"Sedric_Xiao.bg", L"image\\placement\\Xiao\\Sedric_Xiao.png");
	LoadPng(L"Miris.bg", L"image\\placement\\Xiao\\Miris.png");
	LoadPng(L"SedricMirisXiao.basePlacement", L"image\\placement\\Xiao\\Sedric_ver.Miris\\SedricMiris_basePlacement.png");
	LoadPng(L"SedricMirisXiao.base", L"image\\placement\\Xiao\\Sedric_ver.Miris\\Sedric_ver_miris.png");
	LoadPng(L"SedricMirisXiao.Eden", L"image\\placement\\Xiao\\Sedric_ver.Miris\\Sedric_Miris_Eden.png");
	LoadPng(L"SedricMirisXiao.Maricha", L"image\\placement\\Xiao\\Sedric_ver.Miris\\Sedric_Miris_Maricha.png");
	LoadPng(L"SedricMirisXiao.Maxim", L"image\\placement\\Xiao\\Sedric_ver.Miris\\Sedric_Miris_Maxim.png");
	LoadPng(L"MarichaBaseXiao.basePlacement", L"image\\placement\\Xiao\\Maricha_base\\placementXiao_Maricha_base.png");
	LoadPng(L"MarichaBaseXiao.base", L"image\\placement\\Xiao\\Maricha_base\\Maraicha_ver_base.png");
	LoadPng(L"MarichaBaseXiao.SedricMiris", L"image\\placement\\Xiao\\Maricha_base\\SedriMiris_Maricha_base.png");
	LoadPng(L"MarichaBaseXiao.Eden", L"image\\placement\\Xiao\\Maricha_base\\SedricMiris_MarichaBase_Eden.png");
	LoadPng(L"MarichaBaseXiao.Maxim", L"image\\placement\\Xiao\\Maricha_base\\SedricMiris_MarichaBase_Maxim.png");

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
