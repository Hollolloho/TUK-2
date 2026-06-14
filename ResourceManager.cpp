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
	HRESULT hr = image->Load(path.c_str());

	// Load 검사
	// 실패했으면 이미지를 지우고 false 반환
	if (FAILED(hr))
	{
		std::wstring message = L"[ResourceManager] Failed to load image: " + path + L"\n";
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

	// end는 끝이 아닌 못찾았다를 의미하는 위치
	// 찾지 못했으니 nullptr을 반환한다.
	if (iter == imageMap.end())
	{
		return nullptr;
	}

	// iter에는 first(지정한 이름), second(그 이름의 주소) 가 있다
	// 필요한건 주소이니 iter->second를 반환한다.
	return iter->second.get();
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

	std::wstring path = L"test\\cards\\battle_pages\\" + fileName + L".png";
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
	if (name == L"알라스공방") return L"test\\Roland1.png";
	if (name == L"휠스인더스트리") return L"test\\Roland2.png";
	if (name == L"느티나무공방") return L"test\\Roland3.png";
	if (name == L"늙은소년공방") return L"test\\Roland4.png";
	if (name == L"묵공방") return L"test\\Roland5.png";
	if (name == L"랑아공방") return L"test\\Roland6.png";
	if (name == L"크리스탈아틀리에") return L"test\\Roland7.png";
	if (name == L"로직아틀리에") return L"test\\Roland8.png";
	if (name == L"뒤랑달") return L"test\\Roland9.png";
	if (name == L"furioso") return L"test\\Roland10.png";

	if (name == L"역린") return L"test\\Shyao_enemy.png";
	if (name == L"포뢰") return L"test\\Shyao1.png";
	if (name == L"폐안") return L"test\\Shyao2.png";
	if (name == L"초도") return L"test\\Shyao3.png";
	if (name == L"비희") return L"test\\Shyao4.png";
	if (name == L"애자") return L"test\\Shyao5.png";
	if (name == L"금예") return L"test\\Shyao6.png";
	if (name == L"이문") return L"test\\Shyao8.png";
	if (name == L"도철") return L"test\\Shyao9.png";
	if (name == L"화룡참") return L"test\\Shyao10.png";
	if (name == L"협공") return L"test\\Shyao11.png";

	if (name == L"지령이향하는곳") return L"test\\TheIndex1.png";
	if (name == L"지령수행") return L"test\\TheIndex2.png";
	if (name == L"처형") return L"test\\TheIndex3.png";
	if (name == L"지령의뜻") return L"test\\TheIndex4.png";
	if (name == L"믿음") return L"test\\TheIndex5.png";
	if (name == L"기회포착") return L"test\\TheIndex6.png";
	if (name == L"수행자의검") return L"test\\TheIndex7.png";

	if (name == L"물어뜯기") return L"test\\Rats1.png";
	if (name == L"쥐의생존법") return L"test\\Rats2.png";
	if (name == L"더러운타격") return L"test\\Rats3.png";
	if (name == L"내장담기") return L"test\\Rats4.png";
	if (name == L"골목돌파") return L"test\\Rats5.png";
	if (name == L"튀어") return L"test\\Rats6.png";
	if (name == L"가벼운회피") return L"test\\Basic1.png";
	if (name == L"가벼운공격") return L"test\\Basic2.png";
	if (name == L"가벼운방어") return L"test\\Basic3.png";
	if (name == L"공격과수비") return L"test\\Basic4.png";
	if (name == L"집중공격") return L"test\\Basic5.png";
	return L"test\\Roland6.png";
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
		name == L"지령이향하는곳" || name == L"지령수행" ||
		name == L"처형" || name == L"지령의뜻" || name == L"믿음" ||
		name == L"기회포착" || name == L"수행자의검" ||
		name == L"물어뜯기" || name == L"쥐의생존법" ||
		name == L"더러운타격" || name == L"내장담기" ||
		name == L"골목돌파" || name == L"튀어" ||
		GetBattleCardArtKey(pageName) != nullptr;
}

const wchar_t* ResourceManager::GetDiceFaceIconPath(DiceFaceType faceType)
{
	switch (faceType)
	{
	case DiceFaceType::Slash: return L"test\\slash.png";
	case DiceFaceType::Penetrate: return L"test\\penetrate.png";
	case DiceFaceType::Hit: return L"test\\hit.png";
	case DiceFaceType::Block: return L"test\\guard.png";
	case DiceFaceType::Evade: return L"test\\evade.png";
	default: return nullptr;
	}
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
	LoadPng(L"battle.xiao.bg", L"test\\XiaoMap.png");
	LoadPng(L"ketherlibrarian.standing", L"test\\KetherUnit1\\KetherUnit1_Standing.png");
	LoadPng(L"ketherlibrarian.move", L"test\\KetherUnit1\\KetherUnit1_Move.png");
	LoadPng(L"ketherlibrarian.slash", L"test\\KetherUnit1\\KetherUnit1_Slash.png");
	LoadPng(L"ketherlibrarian.penetrate", L"test\\KetherUnit1\\KetherUnit1_Penetrate.png");
	LoadPng(L"ketherlibrarian.hit", L"test\\KetherUnit1\\KetherUnit1_Hit.png");
	LoadPng(L"ketherlibrarian.guard", L"test\\KetherUnit1\\KetherUnit1_Guard.png");
	LoadPng(L"ketherlibrarian.evade", L"test\\KetherUnit1\\KetherUnit1_Evade.png");
	LoadPng(L"ketherlibrarian.damaged", L"test\\KetherUnit1\\KetherUnit1_Damaged.png");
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
	LoadPng(L"indexunit.standing", L"test\\IndexUnit\\IndexUnit_Standing.png");
	LoadPng(L"indexunit.move", L"test\\indexunit\\indexunit_Move.png");
	LoadPng(L"indexunit.slash", L"test\\indexunit\\indexunit_Slash.png");
	LoadPng(L"indexunit.penetrate", L"test\\indexunit\\indexunit_Penetrate.png");
	LoadPng(L"indexunit.hit", L"test\\indexunit\\indexunit_Hit.png");
	LoadPng(L"indexunit.guard", L"test\\indexunit\\indexunit_Guard.png");
	LoadPng(L"indexunit.evade", L"test\\indexunit\\indexunit_Evade.png");
	LoadPng(L"indexunit.damaged", L"test\\indexunit\\indexunit_Damaged.png");
	LoadPng(L"miris.standing", L"test\\miris\\Miris_Standing.png");
	LoadPng(L"miris.move", L"test\\miris\\Miris_Move.png");
	LoadPng(L"miris.slash", L"test\\miris\\Miris_Slash.png");
	LoadPng(L"miris.penetrate", L"test\\miris\\Miris_Penetrate.png");
	LoadPng(L"miris.hit", L"test\\miris\\Miris_Hit.png");
	LoadPng(L"miris.guard", L"test\\miris\\Miris_Guard.png");
	LoadPng(L"miris.evade", L"test\\miris\\Miris_Evade.png");
	LoadPng(L"miris.damaged", L"test\\miris\\Miris_Damaged.png");
	LoadPng(L"miris.s1", L"test\\miris\\Miris_S1.png");
	LoadPng(L"miris.s2", L"test\\miris\\Miris_S2.png");
	LoadPng(L"xiaoego.standing", L"test\\xiaoego\\XiaoEgo_Default.png");
	LoadPng(L"xiaoego.move", L"test\\xiaoego\\XiaoEgo_Move.png");
	LoadPng(L"xiaoego.slash", L"test\\xiaoego\\XiaoEgo_Slash.png");
	LoadPng(L"xiaoego.penetrate", L"test\\xiaoego\\XiaoEgo_Penetrate.png");
	LoadPng(L"xiaoego.hit", L"test\\xiaoego\\XiaoEgo_Hit.png");
	LoadPng(L"xiaoego.guard", L"test\\xiaoego\\XiaoEgo_Guard.png");
	LoadPng(L"xiaoego.evade", L"test\\xiaoego\\XiaoEgo_Evade.png");
	LoadPng(L"xiaoego.damaged", L"test\\xiaoego\\XiaoEgo_Damaged.png");
	for (int i = 1; i <= 5; ++i)
	{
		LoadPng(L"xiaoego.s" + std::to_wstring(i),
			L"test\\xiaoego\\XiaoEgo_S" + std::to_wstring(i) + L".png");
	}
	LoadPng(L"xiaoego.special", L"test\\xiaoego\\XiaoEgo_Special.png");
	LoadPng(L"xiaodistort.standing", L"test\\xiaodistort\\XiaoDistort_Standing.png");
	LoadPng(L"xiaodistort.move", L"test\\xiaodistort\\XiaoDistort_Move.png");
	LoadPng(L"xiaodistort.slash", L"test\\xiaodistort\\XiaoDistort_Slash.png");
	LoadPng(L"xiaodistort.penetrate", L"test\\xiaodistort\\XiaoDistort_Penetrate.png");
	LoadPng(L"xiaodistort.hit", L"test\\xiaodistort\\XiaoDistort_Hit.png");
	LoadPng(L"xiaodistort.guard", L"test\\xiaodistort\\XiaoDistort_Guard.png");
	LoadPng(L"xiaodistort.evade", L"test\\xiaodistort\\XiaoDistort_Evade.png");
	LoadPng(L"xiaodistort.damaged", L"test\\xiaodistort\\XiaoDistort_Damaged.png");
	LoadPng(L"xiaodistort.s1", L"test\\xiaodistort\\XiaoDistort_S1.png");
	LoadPng(L"xiaodistort.s2", L"test\\xiaodistort\\XiaoDistort_S2.png");
	LoadPng(L"xiaodistort.s5", L"test\\xiaodistort\\XiaoDistort_S5.png");
	LoadPng(L"roland.standing", L"test\\Roland\\Roland_Standing.png");
	LoadPng(L"roland.move", L"test\\Roland\\Roland_Move.png");
	LoadPng(L"roland.slash", L"test\\Roland\\Roland_Slash.png");
	LoadPng(L"roland.penetrate", L"test\\Roland\\Roland_Penetrate.png");
	LoadPng(L"roland.hit", L"test\\Roland\\Roland_Hit.png");
	LoadPng(L"roland.guard", L"test\\Roland\\Roland_Guard.png");
	LoadPng(L"roland.evade", L"test\\Roland\\Roland_Evade.png");
	LoadPng(L"roland.damaged", L"test\\Roland\\Roland_Damaged.png");
	for (int i = 1; i <= 15; ++i)
	{
		LoadPng(L"roland.s" + std::to_wstring(i), L"test\\Roland\\Roland_S" + std::to_wstring(i) + L".png");
	}
	LoadPng(L"blacksilence.default", L"test\\BlackSilence\\BlackSilence_Default.png");
	LoadPng(L"blacksilence.standing", L"test\\BlackSilence\\BlackSilence_Standing.png");
	LoadPng(L"blacksilence.move", L"test\\BlackSilence\\BlackSilence_Move.png");
	LoadPng(L"blacksilence.slash", L"test\\BlackSilence\\BlackSilence_Slash.png");
	LoadPng(L"blacksilence.penetrate", L"test\\BlackSilence\\BlackSilence_Penetrate.png");
	LoadPng(L"blacksilence.hit", L"test\\BlackSilence\\BlackSilence_Hit.png");
	LoadPng(L"blacksilence.guard", L"test\\BlackSilence\\BlackSilence_Guard.png");
	LoadPng(L"blacksilence.evade", L"test\\BlackSilence\\BlackSilence_Evade.png");
	LoadPng(L"blacksilence.damaged", L"test\\BlackSilence\\BlackSilence_Damaged.png");
	LoadPng(L"blacksilence.s1", L"test\\BlackSilence\\BlackSilence_Revolver_S1.png");
	LoadPng(L"blacksilence.s2", L"test\\BlackSilence\\BlackSilence_Revolver_S2.png");
	LoadPng(L"blacksilence.s3", L"test\\BlackSilence\\BlackSilence_LongSword_S3.png");
	LoadPng(L"blacksilence.s4", L"test\\BlackSilence\\BlackSilence_LongSword_S4.png");
	LoadPng(L"blacksilence.s5", L"test\\BlackSilence\\BlackSilence_Gauntlet_S5.png");
	LoadPng(L"blacksilence.s6", L"test\\BlackSilence\\BlackSilence_Gauntlet_S6.png");
	LoadPng(L"blacksilence.s7", L"test\\BlackSilence\\BlackSilence_ShortSword_S7.png");
	LoadPng(L"blacksilence.s8", L"test\\BlackSilence\\BlackSilence_Axe_S8.png");
	LoadPng(L"blacksilence.s9", L"test\\BlackSilence\\BlackSilence_Mace_S9.png");
	LoadPng(L"blacksilence.s10", L"test\\BlackSilence\\BlackSilence_GreatSword_S10.png");
	LoadPng(L"blacksilence.s11", L"test\\BlackSilence\\BlackSilence_ShotGun_S11.png");
	LoadPng(L"blacksilence.s12", L"test\\BlackSilence\\BlackSilence_Durandal_S12.png");
	LoadPng(L"blacksilence.s13", L"test\\BlackSilence\\BlackSilence_Durandal_S13.png");
	LoadPng(L"blacksilence.s14", L"test\\BlackSilence\\BlackSilence_Durandal_S14.png");
	LoadPng(L"blacksilence.s15", L"test\\BlackSilence\\BlackSilence_DualWield_S15.png");
	LoadPng(L"ui.dice.ally.off", L"test\\allydiceoff.png");
	LoadPng(L"ui.dice.ally.on", L"test\\allydiceon.png");
	LoadPng(L"ui.dice.enemy.off", L"test\\enemydiceoff.png");
	LoadPng(L"ui.dice.enemy.on", L"test\\enemydiceon.png");
	LoadPng(L"ui.battlepage.ally", L"test\\battlepageui.png");
	LoadPng(L"ui.battlepage.enemy", L"test\\enemybattlepageui.png");
	LoadPng(L"ui.battlecard.detail", L"test\\battlecardui.png");
	LoadPng(L"ui.battlecard.base", L"test\\battlecarduibase.png");
	LoadPng(L"ui.battlecard.art.basic1", L"test\\Basic1.png");
	LoadPng(L"ui.battlecard.art.basic2", L"test\\Basic2.png");
	LoadPng(L"ui.battlecard.art.basic3", L"test\\Basic3.png");
	LoadPng(L"ui.battlecard.art.basic4", L"test\\Basic4.png");
	LoadPng(L"ui.battlecard.art.basic5", L"test\\Basic5.png");
	for (int i = 0; i <= 9; ++i)
	{
		LoadPng(L"ui.number." + std::to_wstring(i), L"test\\num" + std::to_wstring(i) + L".png");
	}
	LoadPng(L"포뢰", L"test\\Shyao1.png");
	LoadPng(L"폐안", L"test\\Shyao2.png");
	LoadPng(L"초도", L"test\\Shyao3.png");
	LoadPng(L"비희", L"test\\Shyao4.png");
	LoadPng(L"애자", L"test\\Shyao5.png");
	LoadPng(L"금예", L"test\\Shyao6.png");
	LoadPng(L"이문", L"test\\Shyao8.png");
	LoadPng(L"도철", L"test\\Shyao9.png");
	LoadPng(L"화룡참", L"test\\Shyao10.png");
	LoadPng(L"협공", L"test\\Shyao11.png");
	LoadPng(L"지령이 향하는 곳", L"test\\TheIndex1.png");
	LoadPng(L"지령 수행", L"test\\TheIndex2.png");
	LoadPng(L"처형", L"test\\TheIndex3.png");
	LoadPng(L"지령의 뜻", L"test\\TheIndex4.png");
	LoadPng(L"믿음", L"test\\TheIndex5.png");
	LoadPng(L"기회 포착", L"test\\TheIndex6.png");
	LoadPng(L"수행자의 검", L"test\\TheIndex7.png");
	LoadPng(L"ui.hpbase.ally", L"test\\hpbaseally.png");
	LoadPng(L"ui.hpbase.enemy", L"test\\hpbaseenemy.png");
	LoadPng(L"ui.battle.frame", L"test\\frameui.png");
	LoadPng(L"ui.battle.frame.on", L"test\\frameuion.png");
	LoadPng(L"ui.act.start", L"test\\actstart.png");
	LoadPng(L"ui.act.victory", L"test\\actvictory.png");
	LoadPng(L"ui.act.defeat", L"test\\actdefeat.png");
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
		if (pair.second != nullptr && !pair.second->IsNull())
		{
			pair.second->Destroy();
		}
	}

	//map 안에 있는 모든 목록을 지움
	imageMap.clear();
	opaqueBoundsMap.clear();
	opaqueBoundsByImage.clear();
}
