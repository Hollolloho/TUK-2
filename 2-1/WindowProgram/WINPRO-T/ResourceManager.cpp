#include "ResourceManager.h"

#include <cwctype>
#include "BattleDice.h"

ResourceManager::ResourceManager()
{

}

ResourceManager::~ResourceManager()
{
	ResourceManager::Clear();
}

bool ResourceManager::LoadPng(const std::wstring& key, const std::wstring& path)
{
	std::wstring resolvedPath = path;
	if (resolvedPath.rfind(L"Asset\\", 0) == 0)
	{
		resolvedPath.replace(0, 5, L"Asset\\");
	}

	auto iter = imageMap.find(key);
	if (iter != imageMap.end())
	{
		if (iter->second != nullptr && !iter->second->IsNull())
		{
			opaqueBoundsByImage.erase(iter->second.get());
			iter->second->Destroy();
		}
		imageMap.erase(iter);
	}

	auto image = std::make_unique<CImage>();

	// path = 경로
	// 경로에 있는 파일을 로드해서 가져옴
	// 이때 c_str()을 쓰는 이유는 형식이 wstring이기 때문에
	HRESULT hr = image->Load(resolvedPath.c_str());

	// Load 검사
	// 실패했으면 이미지를 지우고 false 반환
	if (FAILED(hr))
	{
		std::wstring message = L"[ResourceManager] Failed to load image: " + resolvedPath + L"\n";
		OutputDebugStringW(message.c_str());
		return false;
	}

	int width = image->GetWidth();
	int height = image->GetHeight();
	int left = width;
	int top = height;
	int right = -1;
	int bottom = -1;

	if (image->GetBPP() == 32 && image->GetBits() != nullptr)
	{
		BYTE* bits = static_cast<BYTE*>(image->GetBits());
		int pitch = image->GetPitch();
		for (int y = 0; y < height; ++y)
		{
			BYTE* row = bits + y * pitch;
			for (int x = 0; x < width; ++x)
			{
				BYTE alpha = row[x * 4 + 3];
				if (alpha > 12)
				{
					left = (std::min)(left, x);
					top = (std::min)(top, y);
					right = (std::max)(right, x);
					bottom = (std::max)(bottom, y);
				}
			}
		}
	}
	
	RECT bounds;
	if (right >= left && bottom >= top)
	{
		bounds = { left, top, right + 1, bottom + 1 };
	}
	else
	{
		bounds = { 0, 0, width, height };
	}
	opaqueBoundsMap[key] = bounds;
	opaqueBoundsByImage[image.get()] = bounds;

	imageMap[key] = std::move(image);
	return true;
}

RECT ResourceManager::GetOpaqueBounds(const std::wstring& key)
{
	auto iter = opaqueBoundsMap.find(key);
	if (iter != opaqueBoundsMap.end())
	{
		return iter->second;
	}
	return { 0, 0, 0, 0 };
}

RECT ResourceManager::GetOpaqueBounds(const CImage* image) const
{
	auto bounds = opaqueBoundsByImage.find(image);
	if (bounds != opaqueBoundsByImage.end())
	{
		return bounds->second;
	}

	if (image != nullptr)
	{
		return { 0, 0, image->GetWidth(), image->GetHeight() };
	}
	return { 0, 0, 0, 0 };
}

CImage* ResourceManager::GetImage(const std::wstring& key)
{
	// key와 같은 이름표를 찾고 그 위치를 iter에 저장하라
	// auto : imageMap.find(key)의 결과 타입을 컴파일러가 정해라
	auto iter = imageMap.find(key);

	// end는 못찾았다를 의미하는 위치
	// 찾지 못했으니 nullptr을 반환한다.
	if (iter == imageMap.end())
	{
		return nullptr;
	}

	// iter에는 first(지정한 이름), second(그 이름의 주소) 가 있다
	// 필요한건 주소이니 iter->second를 반환한다.
	return iter->second.get();
}

Gdiplus::Bitmap* ResourceManager::GetBitmap(const std::wstring& path)
{
	std::wstring resolvedPath = path;
	if (resolvedPath.rfind(L"test\\", 0) == 0)
	{
		resolvedPath.replace(0, 5, L"Asset\\");
	}

	auto iter = bitmapMap.find(resolvedPath);
	if (iter != bitmapMap.end())
	{
		return iter->second.get();
	}

	auto bitmap = std::make_unique<Gdiplus::Bitmap>(resolvedPath.c_str());
	if (bitmap->GetLastStatus() != Gdiplus::Ok)
	{
		std::wstring message = L"[ResourceManager] Failed to load bitmap: " + resolvedPath + L"\n";
		OutputDebugStringW(message.c_str());
		return nullptr;
	}

	Gdiplus::Bitmap* result = bitmap.get();
	bitmapMap[resolvedPath] = std::move(bitmap);
	return result;
}

CImage* ResourceManager::GetBattlePageImage(const std::wstring& pageName)
{
	if (pageName.empty())
	{
		return nullptr;
	}

	std::wstring fileName = pageName;

	std::wstring key = L"battle.page." + pageName;
	CImage* cachedImage = GetImage(key);
	if (cachedImage != nullptr)
	{
		return cachedImage;
	}

	std::wstring path = L"Asset\\cards\\battle_pages\\" + fileName + L".png";
	if (!LoadPng(key, path))
	{
		return nullptr;
	}

	return GetImage(key);
}

std::wstring ResourceManager::NormalizeBattlePageName(const std::wstring& pageName)
{
	std::wstring normalized;
	normalized.reserve(pageName.size());
	for (wchar_t ch : pageName)
	{
		if (!iswspace(ch) && ch != L'.')
		{
			normalized.push_back((wchar_t)towlower(ch));
		}
	}
	return normalized;
}

const wchar_t* ResourceManager::GetBattleCardArtPath(const std::wstring& pageName)
{
	const std::wstring name = NormalizeBattlePageName(pageName);
	if (name == L"알라스공방") return L"Asset\\Roland1.png";
	if (name == L"휠스인더스트리") return L"Asset\\Roland2.png";
	if (name == L"느티나무공방") return L"Asset\\Roland3.png";
	if (name == L"늙은소년공방") return L"Asset\\Roland4.png";
	if (name == L"묵공방") return L"Asset\\Roland5.png";
	if (name == L"랑아공방") return L"Asset\\Roland6.png";
	if (name == L"크리스탈아틀리에") return L"Asset\\Roland7.png";
	if (name == L"로직아틀리에") return L"Asset\\Roland8.png";
	if (name == L"뒤랑달") return L"Asset\\Roland9.png";
	if (name == L"furioso") return L"Asset\\Roland10.png";

	if (name == L"역린") return L"Asset\\Shyao_enemy.png";
	if (name == L"포뢰") return L"Asset\\Shyao1.png";
	if (name == L"폐안") return L"Asset\\Shyao2.png";
	if (name == L"초도") return L"Asset\\Shyao3.png";
	if (name == L"비희") return L"Asset\\Shyao4.png";
	if (name == L"애자") return L"Asset\\Shyao5.png";
	if (name == L"금예") return L"Asset\\Shyao6.png";
	if (name == L"이문") return L"Asset\\Shyao8.png";
	if (name == L"도철") return L"Asset\\Shyao9.png";
	if (name == L"화룡참") return L"Asset\\Shyao10.png";
	if (name == L"협공") return L"Asset\\Shyao11.png";

	if (name == L"휘몰아치기-애") return L"Asset\\Liu1_1.png";
	if (name == L"염룡권") return L"Asset\\Liu1_2.png";
	if (name == L"타오르는감정") return L"Asset\\Liu1_3.png";
	if (name == L"불꽃의윤무") return L"Asset\\Liu1_4.png";
	if (name == L"격렬한불꽃") return L"Asset\\Liu1_5.png";
	if (name == L"일점찌르기") return L"Asset\\Liu1_6.png";
	if (name == L"감정의격동") return L"Asset\\Liu2_1.png";
	if (name == L"내면의열혈") return L"Asset\\Liu2_2.png";
	if (name == L"정면돌파") return L"Asset\\Liu2_7.png";
	if (name == L"전면전") return L"Asset\\Liu2_13.png";

	if (name == L"지령이향하는곳") return L"Asset\\TheIndex1.png";
	if (name == L"지령수행") return L"Asset\\TheIndex2.png";
	if (name == L"처형") return L"Asset\\TheIndex3.png";
	if (name == L"지령의뜻") return L"Asset\\TheIndex4.png";
	if (name == L"믿음") return L"Asset\\TheIndex5.png";
	if (name == L"목표포착") return L"Asset\\TheIndex6.png";
	if (name == L"수행자의검") return L"Asset\\TheIndex7.png";

	if (name == L"물어뜯기") return L"Asset\\Rats1.png";
	if (name == L"쥐의생존법") return L"Asset\\Rats2.png";
	if (name == L"더러운타격") return L"Asset\\Rats3.png";
	if (name == L"내장담기") return L"Asset\\Rats4.png";
	if (name == L"골목돌파") return L"Asset\\Rats5.png";
	if (name == L"튀어") return L"Asset\\Rats6.png";
	if (name == L"가벼운회피") return L"Asset\\Basic1.png";
	if (name == L"가벼운공격") return L"Asset\\Basic2.png";
	if (name == L"가벼운방어") return L"Asset\\Basic3.png";
	if (name == L"공격과수비") return L"Asset\\Basic4.png";
	if (name == L"집중공격") return L"Asset\\Basic5.png";
	return L"Asset\\Roland6.png";
}

const wchar_t* ResourceManager::GetBattleCardArtKey(const std::wstring& pageName)
{
	const std::wstring name = NormalizeBattlePageName(pageName);
	if (name == L"가벼운회피") return L"ui.battlecard.art.basic1";
	if (name == L"가벼운공격") return L"ui.battlecard.art.basic2";
	if (name == L"가벼운방어") return L"ui.battlecard.art.basic3";
	if (name == L"공격과수비") return L"ui.battlecard.art.basic4";
	if (name == L"집중공격") return L"ui.battlecard.art.basic5";
	return nullptr;
}

bool ResourceManager::HasRuntimeBattleCardArt(const std::wstring& pageName)
{
	const std::wstring name = NormalizeBattlePageName(pageName);
	return name == L"알라스공방" || name == L"휠스인더스트리" ||
		name == L"느티나무공방" || name == L"늙은소년공방" ||
		name == L"묵공방" || name == L"랑아공방" ||
		name == L"크리스탈아틀리에" || name == L"로직아틀리에" ||
		name == L"뒤랑달" || name == L"furioso" ||
		name == L"역린" || name == L"포뢰" || name == L"폐안" ||
		name == L"초도" || name == L"비희" || name == L"애자" ||
		name == L"금예" || name == L"이문" || name == L"도철" ||
		name == L"화룡참" || name == L"협공" ||
		name == L"휘몰아치기-애" || name == L"염룡권" ||
		name == L"타오르는감정" || name == L"불꽃의윤무" ||
		name == L"격렬한불꽃" || name == L"일점찌르기" ||
		name == L"감정의격동" || name == L"내면의열혈" ||
		name == L"지령이향하는곳" || name == L"지령수행" ||
		name == L"처형" || name == L"지령의뜻" || name == L"믿음" ||
		name == L"목표포착" || name == L"수행자의검" ||
		name == L"정면돌파" ||
		name == L"전면전" ||
		name == L"물어뜯기" || name == L"쥐의생존법" ||
		name == L"더러운타격" || name == L"내장담기" ||
		name == L"골목돌파" || name == L"튀어" ||
		GetBattleCardArtKey(pageName) != nullptr;
}

const wchar_t* ResourceManager::GetDiceFaceIconPath(DiceFaceType faceType, bool isCounter)
{
	if (isCounter)
	{
		switch (faceType)
		{
		case DiceFaceType::Slash: return L"Asset\\counterslash.png";
		case DiceFaceType::Penetrate: return L"Asset\\counterpenetrate.png";
		case DiceFaceType::Hit: return L"Asset\\counterhit.png";
		case DiceFaceType::Block: return L"Asset\\counterblock.png";
		case DiceFaceType::Evade: return L"Asset\\counterevade.png";
		default: return nullptr;
		}
	}
	switch (faceType)
	{
	case DiceFaceType::Slash: return L"Asset\\slash.png";
	case DiceFaceType::Penetrate: return L"Asset\\penetrate.png";
	case DiceFaceType::Hit: return L"Asset\\hit.png";
	case DiceFaceType::Block: return L"Asset\\guard.png";
	case DiceFaceType::Evade: return L"Asset\\evade.png";
	default: return nullptr;
	}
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
	LoadPng(L"mirisSkillPage.bg", L"image\\Library\\MirisBookSkillPage.png");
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
	LoadPng(L"AllBaseXiao.basePlacement", L"image\\placement\\Xiao\\Maricha,Sedric_Base\\placementXiao_Maricha,SedricBase.png");
	LoadPng(L"AllBaseXiao.Sedric", L"image\\placement\\Xiao\\Maricha,Sedric_Base\\Sedric_AllBase.png");
	LoadPng(L"AllBaseXiao.Maxim", L"image\\placement\\Xiao\\Maricha,Sedric_Base\\Maxim_AllBase.png");
	LoadPng(L"AllBaseXiao.Eden", L"image\\placement\\Xiao\\Maricha,Sedric_Base\\Eden_AllBase.png");
	LoadPng(L"AllBaseXiao.Maricha", L"image\\placement\\Xiao\\Maricha,Sedric_Base\\Maraicha_Allbase.png");

	// 전투 리소스
	if (!LoadPng(L"battle.bg", L"Asset\\KetherMap.png"))
	{
		LoadPng(L"battle.bg", L"Asset\\TitleBackground.png");
	}
	LoadPng(L"battle.xiao.bg", L"Asset\\XiaoMap.png");
	LoadPng(L"ketherlibrarian.standing", L"Asset\\KetherUnit1\\KetherUnit1_Standing.png");
	LoadPng(L"ketherlibrarian.move", L"Asset\\KetherUnit1\\KetherUnit1_Move.png");
	LoadPng(L"ketherlibrarian.slash", L"Asset\\KetherUnit1\\KetherUnit1_Slash.png");
	LoadPng(L"ketherlibrarian.penetrate", L"Asset\\KetherUnit1\\KetherUnit1_Penetrate.png");
	LoadPng(L"ketherlibrarian.hit", L"Asset\\KetherUnit1\\KetherUnit1_Hit.png");
	LoadPng(L"ketherlibrarian.guard", L"Asset\\KetherUnit1\\KetherUnit1_Guard.png");
	LoadPng(L"ketherlibrarian.evade", L"Asset\\KetherUnit1\\KetherUnit1_Evade.png");
	LoadPng(L"ketherlibrarian.damaged", L"Asset\\KetherUnit1\\KetherUnit1_Damaged.png");
	LoadPng(L"pete.standing", L"Asset\\Pete\\Pete_Standing.png");
	LoadPng(L"pete.move", L"Asset\\Pete\\Pete_Move.png");
	LoadPng(L"pete.slash", L"Asset\\Pete\\Pete_Slash.png");
	LoadPng(L"pete.penetrate", L"Asset\\Pete\\Pete_Penetrate.png");
	LoadPng(L"pete.hit", L"Asset\\Pete\\Pete_Hit.png");
	LoadPng(L"pete.guard", L"Asset\\Pete\\Pete_Guard.png");
	LoadPng(L"pete.evade", L"Asset\\Pete\\Pete_Evade.png");
	LoadPng(L"pete.damaged", L"Asset\\Pete\\Pete_Damaged.png");
	LoadPng(L"lenny.standing", L"Asset\\Lenny\\Lenny_Standing.png");
	LoadPng(L"lenny.move", L"Asset\\Lenny\\Lenny_Move.png");
	LoadPng(L"lenny.slash", L"Asset\\Lenny\\Lenny_Slash.png");
	LoadPng(L"lenny.penetrate", L"Asset\\Lenny\\Lenny_Penetrate.png");
	LoadPng(L"lenny.hit", L"Asset\\Lenny\\Lenny_Hit.png");
	LoadPng(L"lenny.guard", L"Asset\\Lenny\\Lenny_Guard.png");
	LoadPng(L"lenny.evade", L"Asset\\Lenny\\Lenny_Evade.png");
	LoadPng(L"lenny.damaged", L"Asset\\Lenny\\Lenny_Damaged.png");
	LoadPng(L"mangchi.standing", L"Asset\\Mangchi\\MangChi_Standing.png");
	LoadPng(L"mangchi.move", L"Asset\\Mangchi\\MangChi_Move.png");
	LoadPng(L"mangchi.slash", L"Asset\\Mangchi\\MangChi_Slash.png");
	LoadPng(L"mangchi.penetrate", L"Asset\\Mangchi\\MangChi_Penetrate.png");
	LoadPng(L"mangchi.hit", L"Asset\\Mangchi\\MangChi_Hit.png");
	LoadPng(L"mangchi.guard", L"Asset\\Mangchi\\MangChi_Guard.png");
	LoadPng(L"mangchi.evade", L"Asset\\Mangchi\\MangChi_Evade.png");
	LoadPng(L"mangchi.damaged", L"Asset\\Mangchi\\MangChi_Damaged.png");
	LoadPng(L"indexunit.standing", L"Asset\\IndexUnit\\IndexUnit_Standing.png");
	LoadPng(L"indexunit.move", L"Asset\\indexunit\\indexunit_Move.png");
	LoadPng(L"indexunit.slash", L"Asset\\indexunit\\indexunit_Slash.png");
	LoadPng(L"indexunit.penetrate", L"Asset\\indexunit\\indexunit_Penetrate.png");
	LoadPng(L"indexunit.hit", L"Asset\\indexunit\\indexunit_Hit.png");
	LoadPng(L"indexunit.guard", L"Asset\\indexunit\\indexunit_Guard.png");
	LoadPng(L"indexunit.evade", L"Asset\\indexunit\\indexunit_Evade.png");
	LoadPng(L"indexunit.damaged", L"Asset\\indexunit\\indexunit_Damaged.png");
	LoadPng(L"miris.standing", L"Asset\\miris\\Miris_Standing.png");
	LoadPng(L"miris.move", L"Asset\\miris\\Miris_Move.png");
	LoadPng(L"miris.slash", L"Asset\\miris\\Miris_Slash.png");
	LoadPng(L"miris.penetrate", L"Asset\\miris\\Miris_Penetrate.png");
	LoadPng(L"miris.hit", L"Asset\\miris\\Miris_Hit.png");
	LoadPng(L"miris.guard", L"Asset\\miris\\Miris_Guard.png");
	LoadPng(L"miris.evade", L"Asset\\miris\\Miris_Evade.png");
	LoadPng(L"miris.damaged", L"Asset\\miris\\Miris_Damaged.png");
	LoadPng(L"miris.s1", L"Asset\\miris\\Miris_S1.png");
	LoadPng(L"miris.s2", L"Asset\\miris\\Miris_S2.png");
	LoadPng(L"xiaoego.standing", L"Asset\\xiaoego\\XiaoEgo_Default.png");
	LoadPng(L"xiaoego.move", L"Asset\\xiaoego\\XiaoEgo_Move.png");
	LoadPng(L"xiaoego.slash", L"Asset\\xiaoego\\XiaoEgo_Slash.png");
	LoadPng(L"xiaoego.penetrate", L"Asset\\xiaoego\\XiaoEgo_Penetrate.png");
	LoadPng(L"xiaoego.hit", L"Asset\\xiaoego\\XiaoEgo_Hit.png");
	LoadPng(L"xiaoego.guard", L"Asset\\xiaoego\\XiaoEgo_Guard.png");
	LoadPng(L"xiaoego.evade", L"Asset\\xiaoego\\XiaoEgo_Evade.png");
	LoadPng(L"xiaoego.damaged", L"Asset\\xiaoego\\XiaoEgo_Damaged.png");
	for (int i = 1; i <= 5; ++i)
	{
		LoadPng(L"xiaoego.s" + std::to_wstring(i),
			L"Asset\\xiaoego\\XiaoEgo_S" + std::to_wstring(i) + L".png");
	}
	LoadPng(L"xiaoego.special", L"Asset\\xiaoego\\XiaoEgo_Special.png");
	LoadPng(L"xiaodistort.standing", L"Asset\\xiaodistort\\XiaoDistort_Standing.png");
	LoadPng(L"xiaodistort.move", L"Asset\\xiaodistort\\XiaoDistort_Move.png");
	LoadPng(L"xiaodistort.slash", L"Asset\\xiaodistort\\XiaoDistort_Slash.png");
	LoadPng(L"xiaodistort.penetrate", L"Asset\\xiaodistort\\XiaoDistort_Penetrate.png");
	LoadPng(L"xiaodistort.hit", L"Asset\\xiaodistort\\XiaoDistort_Hit.png");
	LoadPng(L"xiaodistort.guard", L"Asset\\xiaodistort\\XiaoDistort_Guard.png");
	LoadPng(L"xiaodistort.evade", L"Asset\\xiaodistort\\XiaoDistort_Evade.png");
	LoadPng(L"xiaodistort.damaged", L"Asset\\xiaodistort\\XiaoDistort_Damaged.png");
	LoadPng(L"xiaodistort.s1", L"Asset\\xiaodistort\\XiaoDistort_S1.png");
	LoadPng(L"xiaodistort.s2", L"Asset\\xiaodistort\\XiaoDistort_S2.png");
	LoadPng(L"xiaodistort.s5", L"Asset\\xiaodistort\\XiaoDistort_S5.png");
	LoadPng(L"roland.standing", L"Asset\\Roland\\Roland_Standing.png");
	LoadPng(L"roland.move", L"Asset\\Roland\\Roland_Move.png");
	LoadPng(L"roland.slash", L"Asset\\Roland\\Roland_Slash.png");
	LoadPng(L"roland.penetrate", L"Asset\\Roland\\Roland_Penetrate.png");
	LoadPng(L"roland.hit", L"Asset\\Roland\\Roland_Hit.png");
	LoadPng(L"roland.guard", L"Asset\\Roland\\Roland_Guard.png");
	LoadPng(L"roland.evade", L"Asset\\Roland\\Roland_Evade.png");
	LoadPng(L"roland.damaged", L"Asset\\Roland\\Roland_Damaged.png");
	for (int i = 1; i <= 15; ++i)
	{
		LoadPng(L"roland.s" + std::to_wstring(i), L"Asset\\Roland\\Roland_S" + std::to_wstring(i) + L".png");
	}
	LoadPng(L"blacksilence.default", L"Asset\\BlackSilence\\BlackSilence_Default.png");
	LoadPng(L"blacksilence.standing", L"Asset\\BlackSilence\\BlackSilence_Standing.png");
	LoadPng(L"blacksilence.move", L"Asset\\BlackSilence\\BlackSilence_Move.png");
	LoadPng(L"blacksilence.slash", L"Asset\\BlackSilence\\BlackSilence_Slash.png");
	LoadPng(L"blacksilence.penetrate", L"Asset\\BlackSilence\\BlackSilence_Penetrate.png");
	LoadPng(L"blacksilence.hit", L"Asset\\BlackSilence\\BlackSilence_Hit.png");
	LoadPng(L"blacksilence.guard", L"Asset\\BlackSilence\\BlackSilence_Guard.png");
	LoadPng(L"blacksilence.evade", L"Asset\\BlackSilence\\BlackSilence_Evade.png");
	LoadPng(L"blacksilence.damaged", L"Asset\\BlackSilence\\BlackSilence_Damaged.png");
	LoadPng(L"blacksilence.s1", L"Asset\\BlackSilence\\BlackSilence_Revolver_S1.png");
	LoadPng(L"blacksilence.s2", L"Asset\\BlackSilence\\BlackSilence_Revolver_S2.png");
	LoadPng(L"blacksilence.s3", L"Asset\\BlackSilence\\BlackSilence_LongSword_S3.png");
	LoadPng(L"blacksilence.s4", L"Asset\\BlackSilence\\BlackSilence_LongSword_S4.png");
	LoadPng(L"blacksilence.s5", L"Asset\\BlackSilence\\BlackSilence_Gauntlet_S5.png");
	LoadPng(L"blacksilence.s6", L"Asset\\BlackSilence\\BlackSilence_Gauntlet_S6.png");
	LoadPng(L"blacksilence.s7", L"Asset\\BlackSilence\\BlackSilence_ShortSword_S7.png");
	LoadPng(L"blacksilence.s8", L"Asset\\BlackSilence\\BlackSilence_Axe_S8.png");
	LoadPng(L"blacksilence.s9", L"Asset\\BlackSilence\\BlackSilence_Mace_S9.png");
	LoadPng(L"blacksilence.s10", L"Asset\\BlackSilence\\BlackSilence_GreatSword_S10.png");
	LoadPng(L"blacksilence.s11", L"Asset\\BlackSilence\\BlackSilence_ShotGun_S11.png");
	LoadPng(L"blacksilence.s12", L"Asset\\BlackSilence\\BlackSilence_Durandal_S12.png");
	LoadPng(L"blacksilence.s13", L"Asset\\BlackSilence\\BlackSilence_Durandal_S13.png");
	LoadPng(L"blacksilence.s14", L"Asset\\BlackSilence\\BlackSilence_Durandal_S14.png");
	LoadPng(L"blacksilence.s15", L"Asset\\BlackSilence\\BlackSilence_DualWield_S15.png");
	LoadPng(L"ui.dice.ally.off", L"Asset\\allydiceoff.png");
	LoadPng(L"ui.dice.ally.on", L"Asset\\allydiceon.png");
	LoadPng(L"ui.dice.enemy.off", L"Asset\\enemydiceoff.png");
	LoadPng(L"ui.dice.enemy.on", L"Asset\\enemydiceon.png");
	LoadPng(L"ui.battlepage.ally", L"Asset\\battlepageui.png");
	LoadPng(L"ui.battlepage.enemy", L"Asset\\enemybattlepageui.png");
	LoadPng(L"ui.battlecard.detail", L"Asset\\battlecardui.png");
	LoadPng(L"ui.battlecard.base", L"Asset\\battlecarduibase.png");
	LoadPng(L"ui.blacksilence.unused", L"Asset\\blacksilence.png");
	LoadPng(L"ui.battlecard.art.basic1", L"Asset\\Basic1.png");
	LoadPng(L"ui.battlecard.art.basic2", L"Asset\\Basic2.png");
	LoadPng(L"ui.battlecard.art.basic3", L"Asset\\Basic3.png");
	LoadPng(L"ui.battlecard.art.basic4", L"Asset\\Basic4.png");
	LoadPng(L"ui.battlecard.art.basic5", L"Asset\\Basic5.png");
	for (int i = 0; i <= 9; ++i)
	{
		LoadPng(L"ui.number." + std::to_wstring(i), L"Asset\\num" + std::to_wstring(i) + L".png");
	}
	LoadPng(L"포뢰", L"Asset\\Shyao1.png");
	LoadPng(L"폐안", L"Asset\\Shyao2.png");
	LoadPng(L"초도", L"Asset\\Shyao3.png");
	LoadPng(L"비희", L"Asset\\Shyao4.png");
	LoadPng(L"애자", L"Asset\\Shyao5.png");
	LoadPng(L"금예", L"Asset\\Shyao6.png");
	LoadPng(L"이문", L"Asset\\Shyao8.png");
	LoadPng(L"도철", L"Asset\\Shyao9.png");
	LoadPng(L"화룡참", L"Asset\\Shyao10.png");
	LoadPng(L"협공", L"Asset\\Shyao11.png");
	LoadPng(L"지령이 향하는 곳", L"Asset\\TheIndex1.png");
	LoadPng(L"지령 수행", L"Asset\\TheIndex2.png");
	LoadPng(L"처형", L"Asset\\TheIndex3.png");
	LoadPng(L"지령의 뜻", L"Asset\\TheIndex4.png");
	LoadPng(L"믿음", L"Asset\\TheIndex5.png");
	LoadPng(L"목표 포착", L"Asset\\TheIndex6.png");
	LoadPng(L"수행자의 검", L"Asset\\TheIndex7.png");
	LoadPng(L"ui.hpbase.ally", L"Asset\\hpbaseally.png");
	LoadPng(L"ui.hpbase.enemy", L"Asset\\hpbaseenemy.png");
	LoadPng(L"ui.battle.frame", L"Asset\\frameui.png");
	LoadPng(L"ui.battle.frame.on", L"Asset\\frameuion.png");
	LoadPng(L"ui.act.start", L"Asset\\actstart.png");
	LoadPng(L"ui.act.victory", L"Asset\\actvictory.png");
	LoadPng(L"ui.act.defeat", L"Asset\\actdefeat.png");
	LoadPng(L"ui.cursor.default", L"Asset\\MouseCursor1.png");
	LoadPng(L"ui.cursor.click", L"Asset\\MouseCursor3.png");
	LoadPng(L"icon.slash", L"Asset\\slash.png");
	LoadPng(L"icon.penetrate", L"Asset\\penetrate.png");
	LoadPng(L"icon.hit", L"Asset\\hit.png");
	LoadPng(L"icon.guard", L"Asset\\guard.png");
	LoadPng(L"icon.evade", L"Asset\\evade.png");
	LoadPng(L"icon.counterslash", L"Asset\\counterslash.png");
	LoadPng(L"icon.counterpenetrate", L"Asset\\counterpenetrate.png");
	LoadPng(L"icon.counterhit", L"Asset\\counterhit.png");
	LoadPng(L"icon.counterblock", L"Asset\\counterblock.png");
	LoadPng(L"icon.counterevade", L"Asset\\counterevade.png");

}

void ResourceManager::Clear()
{
	// auto& pair : imageMap
	// imageMap에 있는 이미지들을 하나씩 꺼내서 반복한다.
	for (auto& pair : imageMap)
	{
		// pair에는first와 second가 있음
		// first에는 지정한 이름이, second에는 CImage* 형태의 주소값이 들어있다.
		if (pair.second != nullptr && !pair.second->IsNull())
		{
			pair.second->Destroy();
		}
	}

	//map 안에 있는 모든 목록을 지움
	imageMap.clear();
	bitmapMap.clear();
	opaqueBoundsMap.clear();
	opaqueBoundsByImage.clear();
}
