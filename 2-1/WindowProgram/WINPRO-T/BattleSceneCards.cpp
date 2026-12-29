#include "BattleScene.h"
#include "ResourceManager.h"
#include "Renderer.h"

#include <algorithm>
#include <gdiplus.h>
#include <memory>

namespace
{
    constexpr bool kUseOriginalLikeCardLayout = false;
}

void BattleScene::DrawBattlePagePopup(
    HDC hdc,
    const BattleUnit& unit,
    const BattlePage& page,
    int diceCursor,
    int roll,
    bool leftSide)
{
    if (page.name.empty() || diceCursor < 0 || diceCursor >= (int)page.dices.size())
    {
        return;
    }

    Vec2 popupAnchor = unit.position;
    if (isClashAnimating && !isReturningToHome)
    {
        Vec2 focus = GetBattleCameraFocus();
        float zoom = GetBattleCameraZoom();
        int viewportCenterX = (backgroundRect.left + backgroundRect.right) / 2;
        int viewportCenterY = (backgroundRect.top + backgroundRect.bottom) / 2;
        popupAnchor.x = viewportCenterX + (int)((popupAnchor.x - focus.x) * zoom);
        popupAnchor.y = viewportCenterY + (int)((popupAnchor.y - focus.y) * zoom);
    }

    const int width = 430;
    const int height = 357;
    int x = popupAnchor.x + (leftSide ? -470 : 40);
    int y = popupAnchor.y - 390;
    if (x < backgroundRect.left + 36)
    {
        x = backgroundRect.left + 36;
    }
    if (x + width > backgroundRect.right - 36)
    {
        x = backgroundRect.right - 36 - width;
    }
    if (y < backgroundRect.top + 118)
    {
        y = backgroundRect.top + 118;
    }
    RECT panel = { x, y, x + width, y + height };

    bool isAllyPage = unit.character.team == Team::Ally;
    const wchar_t* mappedArtKey = ResourceManager::GetBattleCardArtKey(page.name);
    CImage* mappedArtImage = mappedArtKey != nullptr ? resourceManager->GetImage(mappedArtKey) : nullptr;
    if (ResourceManager::HasRuntimeBattleCardArt(page.name))
    {
        RECT artRect = isAllyPage
            ? RECT{ panel.left + 151, panel.top + 122, panel.left + 379, panel.top + 286 }
        : RECT{ panel.left + 51, panel.top + 122, panel.left + 279, panel.top + 286 };
        Gdiplus::Bitmap* artBitmap = resourceManager->GetBitmap(
            ResourceManager::GetBattleCardArtPath(page.name));
        if (artBitmap != nullptr)
        {
            Gdiplus::Graphics graphics(hdc);
            graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            graphics.DrawImage(
                artBitmap,
                Gdiplus::Rect(
                    artRect.left,
                    artRect.top,
                    artRect.right - artRect.left,
                    artRect.bottom - artRect.top));
        }
    }
    else if (mappedArtImage != nullptr && !mappedArtImage->IsNull())
    {
        RECT artRect = isAllyPage
            ? RECT{ panel.left + 151, panel.top + 122, panel.left + 379, panel.top + 286 }
        : RECT{ panel.left + 51, panel.top + 122, panel.left + 279, panel.top + 286 };
        Renderer::DrawImage(hdc, mappedArtImage, artRect);
    }
    else
    {
        CImage* battlePageImage = resourceManager->GetBattlePageImage(page.name);
        if (battlePageImage != nullptr && !battlePageImage->IsNull())
        {
            RECT sourceArt = { 6, 54, 198, 218 };
            RECT artRect = isAllyPage
                ? RECT{ panel.left + 151, panel.top + 122, panel.left + 379, panel.top + 286 }
            : RECT{ panel.left + 51, panel.top + 122, panel.left + 279, panel.top + 286 };
            Renderer::DrawImageClip(hdc, battlePageImage, sourceArt, artRect);
        }
    }

    CImage* templateImage = isAllyPage ? allyBattlePageUiImage : enemyBattlePageUiImage;
    if (templateImage != nullptr && !templateImage->IsNull())
    {
        Renderer::DrawImage(hdc, templateImage, panel);
    }

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, isAllyPage ? RGB(255, 224, 145) : RGB(255, 190, 245));
    HFONT titleFont = CreateFontW(27, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, HANGUL_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Malgun Gothic");
    HFONT oldFont = (HFONT)SelectObject(hdc, titleFont);
    RECT titleRect = isAllyPage
        ? RECT{ panel.left + 126, panel.top + 39, panel.left + 365, panel.top + 76 }
    : RECT{ panel.left + 54, panel.top + 39, panel.left + 294, panel.top + 76 };
    DrawText(hdc, page.name.c_str(), -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    const BattleDice& currentDice = page.dices[diceCursor];
    RECT combatDieRect = isAllyPage
        ? RECT{ panel.left + 50, panel.top + 48, panel.left + 118, panel.top + 116 }
    : RECT{ panel.left + 312, panel.top + 48, panel.left + 380, panel.top + 116 };
    InflateRect(&combatDieRect, -5, -5);

    HFONT queueFont = CreateFontW(17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, HANGUL_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Arita Buri KR");
    SelectObject(hdc, queueFont);

    if (roll <= 0)
    {
        std::wstring rangeText = std::to_wstring(currentDice.minValue) + L"-" +
            std::to_wstring(currentDice.maxValue);
        RECT rangeRect =
        {
            combatDieRect.left - 18,
            combatDieRect.top - 24,
            combatDieRect.right + 18,
            combatDieRect.top - 1
        };
        SetTextColor(hdc, currentDice.IsDefence() ? RGB(100, 215, 255) : RGB(255, 135, 85));
        DrawText(hdc, rangeText.c_str(), -1, &rangeRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    const int queuedIconSize = 38;
    const int queuedGap = 4;
    int queuedX = isAllyPage ? panel.left + 151 : panel.left + 241;
    const int queuedY = panel.top + 79;
    for (int i = diceCursor + 1; i < (int)page.dices.size(); ++i)
    {
        if (queuedX < panel.left + 8 || queuedX + queuedIconSize > panel.right - 8)
        {
            break;
        }

        const BattleDice& queuedDice = page.dices[i];
        RECT queuedIconRect =
        {
            queuedX,
            queuedY,
            queuedX + queuedIconSize,
            queuedY + queuedIconSize
        };
        DrawFaceIcon(hdc, queuedDice.faceType, queuedIconRect, queuedDice.IsCounter());

        queuedX += isAllyPage
            ? queuedIconSize + queuedGap
            : -(queuedIconSize + queuedGap);
    }

    // Draw over the completed popup so the current die never sits behind its frame.
    if (roll > 0)
    {
        DrawNumberImages(hdc, roll, combatDieRect, 58);
    }
    else
    {
        DrawFaceIcon(hdc, currentDice.faceType, combatDieRect, currentDice.IsCounter());
    }

    SelectObject(hdc, oldFont);
    DeleteObject(queueFont);
    DeleteObject(titleFont);
    SetTextColor(hdc, RGB(0, 0, 0));
}

void BattleScene::DrawFaceIcon(HDC hdc, DiceFaceType faceType, const RECT& rect, bool isCounter)
{
    CImage* icon = GetFaceIcon(faceType, isCounter);
    const wchar_t* iconPath = ResourceManager::GetDiceFaceIconPath(faceType, isCounter);
    if (icon == nullptr || icon->IsNull() || iconPath == nullptr)
    {
        return;
    }

    RECT resourceBounds = resourceManager->GetOpaqueBounds(icon);
    Gdiplus::Rect sourceBounds(
        resourceBounds.left,
        resourceBounds.top,
        resourceBounds.right - resourceBounds.left,
        resourceBounds.bottom - resourceBounds.top);
    if (sourceBounds.Width <= 0 || sourceBounds.Height <= 0)
    {
        Renderer::DrawImage(hdc, icon, rect);
        return;
    }

    const int padding = 3;
    const int availableWidth = (std::max)(1, static_cast<int>(rect.right - rect.left) - padding * 2);
    const int availableHeight = (std::max)(1, static_cast<int>(rect.bottom - rect.top) - padding * 2);
    const double scale = (std::min)(
        static_cast<double>(availableWidth) / sourceBounds.Width,
        static_cast<double>(availableHeight) / sourceBounds.Height);
    const int width = (std::max)(1, static_cast<int>(std::round(sourceBounds.Width * scale)));
    const int height = (std::max)(1, static_cast<int>(std::round(sourceBounds.Height * scale)));
    const int centerX = (rect.left + rect.right) / 2;
    const int centerY = (rect.top + rect.bottom) / 2;
    RECT destination =
    {
        centerX - width / 2,
        centerY - height / 2,
        centerX - width / 2 + width,
        centerY - height / 2 + height
    };
    RECT source =
    {
        sourceBounds.X,
        sourceBounds.Y,
        sourceBounds.X + sourceBounds.Width,
        sourceBounds.Y + sourceBounds.Height
    };

    int savedDc = SaveDC(hdc);
    IntersectClipRect(hdc, rect.left, rect.top, rect.right, rect.bottom);
    Renderer::DrawImageClip(hdc, icon, source, destination);
    RestoreDC(hdc, savedDc);
}

CImage* BattleScene::GetFaceIcon(DiceFaceType faceType, bool isCounter) const
{
    if (isCounter)
    {
        switch (faceType)
        {
        case DiceFaceType::Slash:
            return resourceManager->GetImage(L"icon.counterslash");
        case DiceFaceType::Penetrate:
            return resourceManager->GetImage(L"icon.counterpenetrate");
        case DiceFaceType::Hit:
            return resourceManager->GetImage(L"icon.counterhit");
        case DiceFaceType::Block:
            return resourceManager->GetImage(L"icon.counterblock");
        case DiceFaceType::Evade:
            return resourceManager->GetImage(L"icon.counterevade");
        default:
            return nullptr;
        }
    }
    switch (faceType)
    {
    case DiceFaceType::Slash:
        return resourceManager->GetImage(L"icon.slash");
    case DiceFaceType::Penetrate:
        return resourceManager->GetImage(L"icon.penetrate");
    case DiceFaceType::Hit:
        return resourceManager->GetImage(L"icon.hit");
    case DiceFaceType::Block:
        return resourceManager->GetImage(L"icon.guard");
    case DiceFaceType::Evade:
        return resourceManager->GetImage(L"icon.evade");
    default:
        return nullptr;
    }
}

void BattleScene::DrawEnemyIntentPage(HDC hdc)
{
    if (!isEnemyIntentVisible || visibleEnemyIntentIndex < 0 || visibleEnemyIntentIndex >= (int)enemies.size())
    {
        return;
    }

    const BattleUnit& enemy = enemies[visibleEnemyIntentIndex];
    const SpeedDiceSlot* slot = GetSpeedDiceSlot(enemy, visibleEnemyIntentSlotIndex);
    if (slot == nullptr || !slot->hasPage)
    {
        return;
    }
    const BattlePage* page = slot->equippedPage.id > 0 ? &slot->equippedPage : nullptr;
    if (page == nullptr)
    {
        if (slot->handPageIndex < 0 || slot->handPageIndex >= (int)enemy.hand.size())
        {
            return;
        }
        page = &enemy.hand[slot->handPageIndex];
    }

    Vec2 diceCenter = GetSpeedDiceCenter(enemy, visibleEnemyIntentSlotIndex);
    int cardX = diceCenter.x - 75;
    int cardY = diceCenter.y - 250;
    if (cardY < backgroundRect.top + 112)
    {
        cardY = backgroundRect.top + 112;
    }
    if (cardX < backgroundRect.left + 24)
    {
        cardX = backgroundRect.left + 24;
    }
    if (cardX + 150 > backgroundRect.right - 24)
    {
        cardX = backgroundRect.right - 174;
    }

    DrawBattlePageCard(hdc, *page, cardX, cardY, -1);
}

void BattleScene::DrawSelectedAllyPage(HDC hdc)
{
    if (allies.empty())
    {
        return;
    }

    if (selectedAllyIndex < 0 || selectedAllyIndex >= (int)allies.size())
    {
        return;
    }
    const BattleUnit& ally = allies[selectedAllyIndex];
    const SpeedDiceSlot* slot = GetSpeedDiceSlot(ally, selectedAllySlotIndex);
    if (slot == nullptr || !slot->hasPage || slot->equippedPage.id <= 0)
    {
        return;
    }

    Vec2 diceCenter = GetPlayerSpeedDiceCenter();
    const int width = 320;
    const int height = 270;
    int left = diceCenter.x - width / 2;
    int top = diceCenter.y - height - 24;
    left = std::clamp(left, (int)backgroundRect.left + 20, (int)backgroundRect.right - width - 20);
    top = std::clamp(top, (int)backgroundRect.top + 110, (int)backgroundRect.bottom - height - 18);

    RECT detailRect = { left, top, left + width, top + height };
    DrawRuntimeBattleCard(hdc, detailRect, slot->equippedPage, true, 0.0f, false, &ally);
}

void BattleScene::DrawSpeedDicePagePopup(HDC hdc)
{
    if (!isSpeedPagePopupVisible || visibleSpeedPageUnitIndex < 0)
    {
        return;
    }

    const BattleUnit* unit = nullptr;
    if (visibleSpeedPageIsAlly)
    {
        if (visibleSpeedPageUnitIndex >= (int)allies.size())
        {
            return;
        }
        unit = &allies[visibleSpeedPageUnitIndex];
    }
    else
    {
        if (visibleSpeedPageUnitIndex >= (int)enemies.size())
        {
            return;
        }
        unit = &enemies[visibleSpeedPageUnitIndex];
    }

    const SpeedDiceSlot* slot = GetSpeedDiceSlot(*unit, visibleSpeedPageSlotIndex);
    if (slot == nullptr || !slot->hasPage)
    {
        return;
    }
    const BattlePage* page = slot->equippedPage.id > 0 ? &slot->equippedPage : nullptr;
    if (page == nullptr)
    {
        if (slot->handPageIndex < 0 || slot->handPageIndex >= (int)unit->hand.size())
        {
            return;
        }
        page = &unit->hand[slot->handPageIndex];
    }

    Vec2 diceCenter = GetSpeedDiceCenter(*unit, visibleSpeedPageSlotIndex);
    const int width = 320;
    const int height = 270;
    int left = diceCenter.x - width / 2;
    int top = diceCenter.y - height - 24;

    left = std::clamp(left, (int)backgroundRect.left + 20, (int)backgroundRect.right - width - 20);
    top = std::clamp(top, (int)backgroundRect.top + 110, (int)backgroundRect.bottom - height - 18);

    RECT detailRect = { left, top, left + width, top + height };
    DrawRuntimeBattleCard(hdc, detailRect, *page, true, 0.0f, false, unit);
}

void BattleScene::DrawHand(HDC hdc, const BattleUnit& unit)
{
    for (int i = 0; i < (int)unit.hand.size(); ++i)
    {
        if (i == hoveredCardIndex)
        {
            continue;
        }

        RECT cardRect = GetHandCardRect(unit, i);
        DrawBattlePageCard(hdc, unit.hand[i], cardRect.left, cardRect.top, i, &unit);
    }

    if (hoveredCardIndex >= 0 && hoveredCardIndex < (int)unit.hand.size())
    {
        RECT hoveredRect = GetHandCardRect(unit, hoveredCardIndex);
        DrawBattlePageCard(
            hdc,
            unit.hand[hoveredCardIndex],
            hoveredRect.left,
            hoveredRect.top,
            hoveredCardIndex,
            &unit);
        DrawHoveredCardDetails(hdc, unit);
    }
}

void BattleScene::DrawHoveredCardDetails(HDC hdc, const BattleUnit& unit)
{
    if (hoveredCardIndex < 0 || hoveredCardIndex >= (int)unit.hand.size())
    {
        return;
    }

    const BattlePage& page = unit.hand[hoveredCardIndex];
    RECT cardRect = GetHandCardRect(unit, hoveredCardIndex);

    const int width = 520;
    const int height = 439;
    int left = (cardRect.left + cardRect.right) / 2 - width / 2;
    int top = cardRect.top - height - 18;
    left = std::clamp(left, (int)backgroundRect.left + 20, (int)backgroundRect.right - width - 20);
    top = std::clamp(top, (int)backgroundRect.top + 110, (int)backgroundRect.bottom - height - 10);

    RECT detailRect = { left, top, left + width, top + height };
    DrawRuntimeBattleCard(hdc, detailRect, page, true, 0.0f, false, &unit);
}

void BattleScene::DrawRuntimeBattleCard(
    HDC hdc,
    const RECT& dest,
    const BattlePage& page,
    bool detailed,
    float rotationDegrees,
    bool cacheOnly,
    const BattleUnit* owner)
{
    std::wstring cacheKey = kUseOriginalLikeCardLayout ? L"original|" : L"clean|";
    cacheKey += detailed ? L"detail|" : L"base|";
    cacheKey += page.name + L"|cost:" + std::to_wstring(page.cost);
    for (const BattleDice& dice : page.dices)
    {
        cacheKey += L"|" + std::to_wstring((int)dice.faceType) + L":" +
            std::to_wstring(dice.minValue) + L"-" + std::to_wstring(dice.maxValue) +
            L":" + dice.effectText;
    }

    Gdiplus::Bitmap* composite = nullptr;
    composite = Renderer::FindCachedBitmap(cacheKey);
    if (composite != nullptr)
    {
    }
    else
    {
        const wchar_t* templatePath = detailed
            ? L"Asset\\battlecardui.png"
            : L"Asset\\battlecarduibase.png";
        Gdiplus::Bitmap* templateBitmap = resourceManager->GetBitmap(templatePath);
        Gdiplus::Bitmap* artBitmap = resourceManager->GetBitmap(
            ResourceManager::GetBattleCardArtPath(page.name));
        if (templateBitmap == nullptr || artBitmap == nullptr)
        {
            return;
        }

        const int canvasWidth = (int)templateBitmap->GetWidth();
        const int canvasHeight = (int)templateBitmap->GetHeight();
        auto renderedCard = std::make_unique<Gdiplus::Bitmap>(canvasWidth, canvasHeight, PixelFormat32bppARGB);
        Gdiplus::Graphics canvas(renderedCard.get());
        canvas.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
        canvas.SetCompositingQuality(Gdiplus::CompositingQualityHighQuality);
        canvas.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        canvas.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        canvas.Clear(Gdiplus::Color(0, 0, 0, 0));

        Gdiplus::Rect artRect = detailed
            ? Gdiplus::Rect(76, 414, 430, 315)
            : Gdiplus::Rect(82, 365, 638, 430);
        canvas.DrawImage(artBitmap, artRect);
        canvas.DrawImage(templateBitmap, 0, 0, canvasWidth, canvasHeight);

        std::unique_ptr<Gdiplus::FontFamily> fontFamily = Renderer::CreateCardFontFamily();
        const float titleSize = detailed ? 40.0f : (kUseOriginalLikeCardLayout ? 64.0f : 56.0f);
        const float bodySize = detailed ? 31.0f : 24.0f;
        Gdiplus::Font titleFont(fontFamily.get(), titleSize, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font bodyFont(fontFamily.get(), bodySize, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font effectFont(fontFamily.get(), 24.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush detailTitleBrush(Gdiplus::Color(255, 238, 220, 180));
        Gdiplus::SolidBrush baseTitleBrush(Gdiplus::Color(255, 28, 24, 20));
        Gdiplus::SolidBrush attackBrush(Gdiplus::Color(255, 250, 110, 70));
        Gdiplus::SolidBrush defenceBrush(Gdiplus::Color(255, 90, 200, 245));
        Gdiplus::SolidBrush effectBrush(Gdiplus::Color(255, 220, 220, 205));
        Gdiplus::SolidBrush* titleBrush = detailed ? &detailTitleBrush : &baseTitleBrush;
        if (detailed)
        {
            Gdiplus::StringFormat titleFormat;
            titleFormat.SetAlignment(Gdiplus::StringAlignmentNear);
            titleFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            titleFormat.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            Gdiplus::RectF titleRect(111.0f, 278.0f, 344.0f, 68.0f);
            Gdiplus::GraphicsState titleState = canvas.Save();
            canvas.TranslateTransform(283.0f, 312.0f);
            canvas.RotateTransform(-4.0f);
            canvas.TranslateTransform(-283.0f, -312.0f);
            canvas.DrawString(page.name.c_str(), -1, &titleFont, titleRect, &titleFormat, titleBrush);
            canvas.Restore(titleState);
        }
        else
        {
            Gdiplus::StringFormat titleFormat;
            titleFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
            titleFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            titleFormat.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            Gdiplus::RectF titleRect(106.0f, 250.0f, 610.0f, 100.0f);
            Gdiplus::GraphicsState titleState = canvas.Save();
            canvas.TranslateTransform(411.0f, 300.0f);
            canvas.RotateTransform(-6.5f);
            canvas.TranslateTransform(-411.0f, -300.0f);
            canvas.DrawString(page.name.c_str(), -1, &titleFont, titleRect, &titleFormat, titleBrush);
            canvas.Restore(titleState);
        }

        if (detailed)
        {
            int y = 350;
            for (const BattleDice& dice : page.dices)
            {
                const wchar_t* iconPath = ResourceManager::GetDiceFaceIconPath(dice.faceType, dice.IsCounter());
                Gdiplus::Bitmap* iconBitmap =
                    iconPath != nullptr ? resourceManager->GetBitmap(iconPath) : nullptr;
                if (iconBitmap != nullptr)
                {
                    canvas.DrawImage(iconBitmap,
                        Gdiplus::Rect(600, y - 31, 96, 96),
                        20, 20, 264, 264, Gdiplus::UnitPixel);
                }

                std::wstring line = std::to_wstring(dice.minValue) + L"-" + std::to_wstring(dice.maxValue);
                Gdiplus::SolidBrush* brush = dice.IsDefence() ? &defenceBrush : &attackBrush;
                canvas.DrawString(line.c_str(), -1, &bodyFont, Gdiplus::PointF(704.0f, (Gdiplus::REAL)y + 1.0f), brush);
                if (!dice.effectText.empty())
                {
                    Gdiplus::RectF effectRect(790.0f, (Gdiplus::REAL)y, 205.0f, 60.0f);
                    canvas.DrawString(dice.effectText.c_str(), -1, &effectFont, effectRect, nullptr, &effectBrush);
                }
                y += 92;
            }
        }
        else
        {
            Gdiplus::Font costFont(fontFamily.get(), 96.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::SolidBrush costOutlineBrush(Gdiplus::Color(255, 18, 14, 8));
            Gdiplus::SolidBrush costBrush(Gdiplus::Color(255, 255, 220, 90));
            std::wstring costText = std::to_wstring(page.cost);
            Gdiplus::RectF costRect(58.0f, 44.0f, 126.0f, 116.0f);
            Gdiplus::StringFormat costFormat;
            costFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
            costFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            for (int offsetY = -3; offsetY <= 3; offsetY += 3)
            {
                for (int offsetX = -3; offsetX <= 3; offsetX += 3)
                {
                    if (offsetX == 0 && offsetY == 0)
                    {
                        continue;
                    }
                    Gdiplus::RectF outlineRect = costRect;
                    outlineRect.X += (Gdiplus::REAL)offsetX;
                    outlineRect.Y += (Gdiplus::REAL)offsetY;
                    canvas.DrawString(
                        costText.c_str(),
                        -1,
                        &costFont,
                        outlineRect,
                        &costFormat,
                        &costOutlineBrush);
                }
            }
            canvas.DrawString(costText.c_str(), -1, &costFont, costRect, &costFormat, &costBrush);

            const int iconSize = 160;
            const int iconGap = -14;
            const int gapCount = page.dices.empty() ? 0 : (int)page.dices.size() - 1;
            const int totalIconWidth = (int)page.dices.size() * iconSize +
                gapCount * iconGap;
            int iconX = (canvasWidth - totalIconWidth) / 2;
            const int iconY = canvasHeight - 190;
            for (const BattleDice& dice : page.dices)
            {
                const wchar_t* iconPath = ResourceManager::GetDiceFaceIconPath(dice.faceType, dice.IsCounter());
                Gdiplus::Bitmap* iconBitmap =
                    iconPath != nullptr ? resourceManager->GetBitmap(iconPath) : nullptr;
                if (iconBitmap != nullptr)
                {
                    canvas.DrawImage(iconBitmap,
                        Gdiplus::Rect(iconX, iconY, iconSize, iconSize),
                        20, 20, 264, 264, Gdiplus::UnitPixel);
                }
                iconX += iconSize + iconGap;
            }
        }

        composite = Renderer::StoreCachedBitmap(cacheKey, std::move(renderedCard));
    }

    if (cacheOnly)
    {
        return;
    }

    Gdiplus::Graphics screen(hdc);
    screen.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
    screen.SetCompositingQuality(Gdiplus::CompositingQualityHighSpeed);
    screen.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
    screen.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);

    float width = (float)(dest.right - dest.left);
    float height = (float)(dest.bottom - dest.top);
    float centerX = (dest.left + dest.right) * 0.5f;
    float centerY = (dest.top + dest.bottom) * 0.5f;
    Gdiplus::Matrix transform;
    if (!kUseOriginalLikeCardLayout)
    {
        rotationDegrees = 0.0f;
    }
    transform.Translate(centerX, centerY);
    transform.Rotate(rotationDegrees);
    transform.Translate(-width * 0.5f, -height * 0.5f);
    screen.SetTransform(&transform);
    screen.DrawImage(composite, Gdiplus::RectF(0.0f, 0.0f, width, height));
    screen.ResetTransform();

    const bool showBlackSilenceUnusedIcon =
        owner != nullptr &&
        owner->character.corePage.id == 2001 &&
        page.id >= 2001 &&
        page.id <= 2009 &&
        owner->usedBlackSilencePageIds.find(page.id) ==
            owner->usedBlackSilencePageIds.end();
    if (showBlackSilenceUnusedIcon && detailed)
    {
        CImage* unusedIcon = resourceManager->GetImage(L"ui.blacksilence.unused");
        if (unusedIcon != nullptr && !unusedIcon->IsNull())
        {
            const int iconSize = (std::max)(
                32,
                static_cast<int>((dest.right - dest.left) / 8));
            RECT iconRect =
            {
                dest.left + (dest.right - dest.left) / 7,
                dest.top + (dest.bottom - dest.top) / 18,
                dest.left + (dest.right - dest.left) / 7 + iconSize,
                dest.top + (dest.bottom - dest.top) / 18 + iconSize
            };
            Renderer::DrawImage(hdc, unusedIcon, iconRect);
        }
    }
}

void BattleScene::DrawBattlePageCard(
    HDC hdc,
    const BattlePage& page,
    int x,
    int y,
    int index,
    const BattleUnit* owner)
{
    const int cardWidth = 150;
    const int cardHeight = 199;
    RECT cardRect = { x, y, x + cardWidth, y + cardHeight };
    bool hasRuntimeArt = ResourceManager::HasRuntimeBattleCardArt(page.name);
    CImage* battlePageImage = hasRuntimeArt ? nullptr : resourceManager->GetBattlePageImage(page.name);
    HBRUSH oldBrush = nullptr;
    RECT shadowRect = { cardRect.left + 10, cardRect.top + 12, cardRect.right + 10, cardRect.bottom + 12 };
    HBRUSH shadowBrush = CreateSolidBrush(RGB(0, 0, 0));
    oldBrush = (HBRUSH)SelectObject(hdc, shadowBrush);
    RoundRect(hdc, shadowRect.left, shadowRect.top, shadowRect.right, shadowRect.bottom, 8, 8);
    SelectObject(hdc, oldBrush);
    DeleteObject(shadowBrush);

    if (hasRuntimeArt)
    {
        DrawRuntimeBattleCard(hdc, cardRect, page, false, 0.0f);
    }
    else if (battlePageImage != nullptr && !battlePageImage->IsNull())
    {
        Renderer::DrawImage(hdc, battlePageImage, cardRect);
    }
    else if (cardImage != nullptr && !cardImage->IsNull())
    {
        Renderer::DrawImage(hdc, cardImage, cardRect);
    }
    else
    {
        HBRUSH cardBrush = CreateSolidBrush(RGB(230, 230, 230));
        oldBrush = (HBRUSH)SelectObject(hdc, cardBrush);
        RoundRect(hdc, cardRect.left, cardRect.top, cardRect.right, cardRect.bottom, 8, 8);
        SelectObject(hdc, oldBrush);
        DeleteObject(cardBrush);
    }

    COLORREF frameColor = index == selectedCardIndex ? RGB(255, 230, 100) : RGB(60, 48, 36);
    HPEN framePen = CreatePen(PS_SOLID, index == selectedCardIndex ? 3 : 1, frameColor);
    HPEN oldPen = (HPEN)SelectObject(hdc, framePen);
    HBRUSH nullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
    oldBrush = (HBRUSH)SelectObject(hdc, nullBrush);
    RoundRect(hdc, cardRect.left, cardRect.top, cardRect.right, cardRect.bottom, 8, 8);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(framePen);

    const bool showBlackSilenceUnusedIcon =
        owner != nullptr &&
        owner->character.corePage.id == 2001 &&
        page.id >= 2001 &&
        page.id <= 2009 &&
        owner->usedBlackSilencePageIds.find(page.id) ==
            owner->usedBlackSilencePageIds.end();
    if (showBlackSilenceUnusedIcon)
    {
        CImage* unusedIcon = resourceManager->GetImage(L"ui.blacksilence.unused");
        if (unusedIcon != nullptr && !unusedIcon->IsNull())
        {
            RECT iconRect = { x + 43, y + 10, x + 75, y + 42 };
            Renderer::DrawImage(hdc, unusedIcon, iconRect);
        }
    }

    if (hasRuntimeArt || (battlePageImage != nullptr && !battlePageImage->IsNull()))
    {
        return;
    }

    RECT costRect = { x + 16, y + 12, x + 42, y + 38 };
    HBRUSH costBrush = CreateSolidBrush(RGB(16, 64, 130));
    oldBrush = (HBRUSH)SelectObject(hdc, costBrush);
    Ellipse(hdc, costRect.left, costRect.top, costRect.right, costRect.bottom);
    SelectObject(hdc, oldBrush);
    DeleteObject(costBrush);

    SetBkMode(hdc, TRANSPARENT);

    std::wstring costText = std::to_wstring(page.cost);
    SetTextColor(hdc, RGB(12, 10, 6));
    RECT costShadowRect = costRect;
    OffsetRect(&costShadowRect, 1, 1);
    DrawText(hdc, costText.c_str(), -1, &costShadowRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SetTextColor(hdc, RGB(255, 220, 90));
    DrawText(hdc, costText.c_str(), -1, &costRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT nameRect = { x + 12, y + 36, x + cardWidth - 10, y + 72 };
    SetTextColor(hdc, RGB(25, 20, 18));
    DrawText(hdc, page.name.c_str(), (int)page.name.length(), &nameRect, DT_CENTER | DT_WORDBREAK);

    std::wstring diceText = L"Dice: " + std::to_wstring((int)page.dices.size());
    SetTextColor(hdc, RGB(235, 210, 160));
    RECT diceRect = { x + 12, y + cardHeight - 36, x + cardWidth - 12, y + cardHeight - 12 };
    DrawText(hdc, diceText.c_str(), -1, &diceRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SetTextColor(hdc, RGB(0, 0, 0));
}
