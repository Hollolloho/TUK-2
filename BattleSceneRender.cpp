#include "BattleScene.h"
#include "ResourceManager.h"
#include "Renderer.h"

#include <algorithm>
#include <cmath>
#include <gdiplus.h>
#include <memory>

void BattleScene::DrawBattleEffects(HDC hdc)
{
    for (const BattleEffectEvent& effect : battleEffects)
    {
        if (effect.elapsed < effect.startDelay)
        {
            continue;
        }

        const float localElapsed = effect.elapsed - effect.startDelay;
        const wchar_t* fallbackPath = GetBattleEffectAssetPath(effect.type);
        const std::wstring path = !effect.imagePath.empty()
            ? effect.imagePath
            : (effect.path.empty() ? fallbackPath : effect.path);
        if (path.empty())
        {
            continue;
        }

        Gdiplus::Bitmap* bitmap = resourceManager->GetBitmap(path);
        if (bitmap == nullptr || bitmap->GetLastStatus() != Gdiplus::Ok)
        {
            continue;
        }

        const bool animatedSheet =
            effect.frameColumns > 1 && effect.frameRows > 1 &&
            effect.totalFrames > 1 &&
            effect.frameWidth > 0 && effect.frameHeight > 0;
        const float animatedBaseSize =
            effect.type == BattleEffectType::ReturnHome ? 190.0f : 140.0f;
        const int width = (std::max)(1, (int)std::lround(
            (animatedSheet ? animatedBaseSize : (float)bitmap->GetWidth()) * effect.scale));
        const int height = (std::max)(1, (int)std::lround(
            (animatedSheet ? animatedBaseSize : (float)bitmap->GetHeight()) * effect.scale));
        const int left = effect.position.x - width / 2;
        const int top = effect.position.y - height / 2;

        Gdiplus::Graphics graphics(hdc);
        graphics.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
        graphics.SetCompositingQuality(Gdiplus::CompositingQualityHighSpeed);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        const float progress = effect.duration > 0.0f
            ? std::clamp(localElapsed / effect.duration, 0.0f, 1.0f)
            : 1.0f;
        Gdiplus::ColorMatrix alphaMatrix =
        {
            1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f - progress, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f, 1.0f
        };
        Gdiplus::ImageAttributes imageAttributes;
        imageAttributes.SetColorMatrix(
            &alphaMatrix,
            Gdiplus::ColorMatrixFlagsDefault,
            Gdiplus::ColorAdjustTypeBitmap);
        if (animatedSheet)
        {
            constexpr int startFrame = 4;
            constexpr int endFrame = 15;
            constexpr int usableFrames = endFrame - startFrame + 1;
            const int frameIndex = std::clamp(
                startFrame + (int)(progress * usableFrames),
                startFrame,
                endFrame);
            const int srcX = (frameIndex % effect.frameColumns) * effect.frameWidth;
            const int srcY = (frameIndex / effect.frameColumns) * effect.frameHeight;
            graphics.DrawImage(
                bitmap,
                Gdiplus::Rect(left, top, width, height),
                srcX,
                srcY,
                effect.frameWidth,
                effect.frameHeight,
                Gdiplus::UnitPixel,
                &imageAttributes);
        }
        else if (effect.mirrored)
        {
            Gdiplus::GraphicsState state = graphics.Save();
            graphics.TranslateTransform((Gdiplus::REAL)(left * 2 + width), 0.0f);
            graphics.ScaleTransform(-1.0f, 1.0f);
            graphics.DrawImage(
                bitmap,
                Gdiplus::Rect(left, top, width, height),
                0,
                0,
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                Gdiplus::UnitPixel,
                &imageAttributes);
            graphics.Restore(state);
        }
        else
        {
            graphics.DrawImage(
                bitmap,
                Gdiplus::Rect(left, top, width, height),
                0,
                0,
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                Gdiplus::UnitPixel,
                &imageAttributes);
        }
    }
}

void BattleScene::DrawBar(HDC hdc, const RECT& rect, int value, int maxValue, COLORREF fillColor, COLORREF backColor)
{
    HBRUSH backBrush = CreateSolidBrush(backColor);
    FillRect(hdc, &rect, backBrush);
    DeleteObject(backBrush);

    int clampedMax = maxValue > 0 ? maxValue : 1;
    int clampedValue = value;
    if (clampedValue < 0)
    {
        clampedValue = 0;
    }
    if (clampedValue > clampedMax)
    {
        clampedValue = clampedMax;
    }

    RECT fill = rect;
    fill.right = fill.left + (rect.right - rect.left) * clampedValue / clampedMax;
    HBRUSH fillBrush = CreateSolidBrush(fillColor);
    FillRect(hdc, &fill, fillBrush);
    DeleteObject(fillBrush);

    HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(115, 95, 70));
    HPEN oldPen = (HPEN)SelectObject(hdc, borderPen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, rect.left, rect.top, rect.right, rect.bottom);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(borderPen);
}

void BattleScene::DrawTopBattleFrame(HDC hdc)
{
    CImage* frameImage = battleFrameImage;
    if (isClashButtonHovered && battleFrameOnImage != nullptr && !battleFrameOnImage->IsNull())
    {
        frameImage = battleFrameOnImage;
    }

    if (frameImage != nullptr && !frameImage->IsNull())
    {
        RECT dest = backgroundRect;
        int sourceWidth = frameImage->GetWidth();
        int sourceHeight = frameImage->GetHeight();
        int screenWidth = backgroundRect.right - backgroundRect.left;
        int screenHeight = backgroundRect.bottom - backgroundRect.top;
        if (sourceWidth > 0 && sourceHeight > 0 &&
            sourceWidth * screenHeight != sourceHeight * screenWidth)
        {
            if (sourceWidth * screenHeight > sourceHeight * screenWidth)
            {
                int scaledHeight = screenWidth * sourceHeight / sourceWidth;
                int yOffset = (screenHeight - scaledHeight) / 2;
                dest.top = backgroundRect.top + yOffset;
                dest.bottom = dest.top + scaledHeight;
            }
            else
            {
                int scaledWidth = screenHeight * sourceWidth / sourceHeight;
                int xOffset = (screenWidth - scaledWidth) / 2;
                dest.left = backgroundRect.left + xOffset;
                dest.right = dest.left + scaledWidth;
            }
        }

        Renderer::DrawImage(hdc, frameImage, dest);
        return;
    }

    int width = backgroundRect.right - backgroundRect.left;
    RECT topShade = { backgroundRect.left, backgroundRect.top, backgroundRect.right, backgroundRect.top + 82 };
    HBRUSH shadeBrush = CreateSolidBrush(RGB(8, 7, 7));
    FillRect(hdc, &topShade, shadeBrush);
    DeleteObject(shadeBrush);

    HPEN goldPen = CreatePen(PS_SOLID, 2, RGB(120, 82, 34));
    HPEN redPen = CreatePen(PS_SOLID, 3, RGB(105, 20, 28));
    HPEN dimPen = CreatePen(PS_SOLID, 1, RGB(45, 32, 24));
    HPEN oldPen = (HPEN)SelectObject(hdc, dimPen);

    int centerX = (backgroundRect.left + backgroundRect.right) / 2;
    int y = backgroundRect.top + 42;
    MoveToEx(hdc, backgroundRect.left + 70, y + 14, nullptr);
    LineTo(hdc, centerX - 90, y + 2);
    MoveToEx(hdc, centerX + 90, y + 2, nullptr);
    LineTo(hdc, backgroundRect.right - 70, y + 14);

    SelectObject(hdc, redPen);
    MoveToEx(hdc, backgroundRect.left + width / 5, y, nullptr);
    LineTo(hdc, centerX - 92, y);
    MoveToEx(hdc, centerX + 92, y, nullptr);
    LineTo(hdc, backgroundRect.right - width / 5, y);

    SelectObject(hdc, goldPen);
    MoveToEx(hdc, backgroundRect.left + 84, y + 18, nullptr);
    LineTo(hdc, backgroundRect.left + width / 5 - 20, y + 5);
    MoveToEx(hdc, backgroundRect.right - 84, y + 18, nullptr);
    LineTo(hdc, backgroundRect.right - width / 5 + 20, y + 5);

    RECT turnRect = { centerX - 56, backgroundRect.top + 14, centerX + 56, backgroundRect.top + 68 };
    HBRUSH centerBrush = CreateSolidBrush(RGB(20, 18, 16));
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, centerBrush);
    SelectObject(hdc, goldPen);
    Ellipse(hdc, turnRect.left, turnRect.top, turnRect.right, turnRect.bottom);
    SelectObject(hdc, oldBrush);
    DeleteObject(centerBrush);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(235, 215, 150));
    std::wstring turnText = L"제 " + std::to_wstring(turn) + L" 막";
    RECT textRect = { centerX - 80, backgroundRect.top + 22, centerX + 80, backgroundRect.top + 62 };
    DrawText(hdc, turnText.c_str(), -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldPen);
    DeleteObject(dimPen);
    DeleteObject(redPen);
    DeleteObject(goldPen);
}

void BattleScene::DrawActOverlay(HDC hdc)
{
    if (actOverlayType == ActOverlayType::None)
    {
        return;
    }

    CImage* overlayImage = nullptr;
    if (actOverlayType == ActOverlayType::Start)
    {
        overlayImage = actStartImage;
    }
    else if (actOverlayType == ActOverlayType::Victory)
    {
        overlayImage = actVictoryImage;
    }
    else if (actOverlayType == ActOverlayType::Defeat)
    {
        overlayImage = actDefeatImage;
    }

    int screenWidth = backgroundRect.right - backgroundRect.left;
    int screenHeight = backgroundRect.bottom - backgroundRect.top;

    HDC dimDC = CreateCompatibleDC(hdc);
    HBITMAP dimBitmap = CreateCompatibleBitmap(hdc, screenWidth, screenHeight);
    HBITMAP oldDimBitmap = (HBITMAP)SelectObject(dimDC, dimBitmap);
    HBRUSH dimBrush = CreateSolidBrush(RGB(0, 0, 0));
    RECT dimRect = { 0, 0, screenWidth, screenHeight };
    FillRect(dimDC, &dimRect, dimBrush);

    BLENDFUNCTION blend{};
    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = actOverlayType == ActOverlayType::Start ? 70 : 120;
    blend.AlphaFormat = 0;
    AlphaBlend(hdc, backgroundRect.left, backgroundRect.top, screenWidth, screenHeight,
        dimDC, 0, 0, screenWidth, screenHeight, blend);

    SelectObject(dimDC, oldDimBitmap);
    DeleteObject(dimBrush);
    DeleteObject(dimBitmap);
    DeleteDC(dimDC);

    if (overlayImage != nullptr && !overlayImage->IsNull())
    {
        int sourceWidth = overlayImage->GetWidth();
        int sourceHeight = overlayImage->GetHeight();
        if (sourceWidth > 0 && sourceHeight > 0)
        {
            if (actOverlayType == ActOverlayType::Start)
            {
                Renderer::DrawImage(hdc, overlayImage, backgroundRect);
            }
            else
            {
                int maxWidth = screenWidth * 70 / 100;
                int maxHeight = screenHeight * 44 / 100;
                int drawWidth = maxWidth;
                int drawHeight = drawWidth * sourceHeight / sourceWidth;
                if (drawHeight > maxHeight)
                {
                    drawHeight = maxHeight;
                    drawWidth = drawHeight * sourceWidth / sourceHeight;
                }

                int centerY = backgroundRect.top + screenHeight / 2;
                RECT dest =
                {
                    backgroundRect.left + (screenWidth - drawWidth) / 2,
                    centerY - drawHeight / 2,
                    backgroundRect.left + (screenWidth + drawWidth) / 2,
                    centerY + drawHeight / 2
                };
                Renderer::DrawImage(hdc, overlayImage, dest);
                return;
            }
        }
    }

    SetBkMode(hdc, TRANSPARENT);
    if (actOverlayType == ActOverlayType::Start)
    {
        int titleHeight = screenHeight / 15;
        if (titleHeight < 42)
        {
            titleHeight = 42;
        }
        int subtitleHeight = screenHeight / 45;
        if (subtitleHeight < 18)
        {
            subtitleHeight = 18;
        }
        HFONT titleFont = CreateFont(
            titleHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arita Buri KR");
        HFONT subtitleFont = CreateFont(
            subtitleHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arita Buri KR");
        HFONT oldFont = (HFONT)SelectObject(hdc, titleFont);

        std::wstring titleText = L"제 " + std::to_wstring(turn) + L" 막";
        int titleCenterY = backgroundRect.top + screenHeight * 50 / 100;
        RECT shadowTitleRect =
        {
            backgroundRect.left + 3,
            titleCenterY - titleHeight,
            backgroundRect.right + 3,
            titleCenterY + titleHeight
        };
        RECT titleRect =
        {
            backgroundRect.left,
            titleCenterY - titleHeight,
            backgroundRect.right,
            titleCenterY + titleHeight
        };

        SetTextColor(hdc, RGB(52, 35, 20));
        DrawText(hdc, titleText.c_str(), -1, &shadowTitleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SetTextColor(hdc, RGB(255, 238, 198));
        DrawText(hdc, titleText.c_str(), -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, subtitleFont);
        std::wstring subtitleText = L"총류의 층 - " + std::to_wstring(stage) + L"번째 무대";
        int subtitleCenterY = backgroundRect.top + screenHeight * 60 / 100;
        RECT shadowSubtitleRect =
        {
            backgroundRect.left + 2,
            subtitleCenterY - subtitleHeight,
            backgroundRect.right + 2,
            subtitleCenterY + subtitleHeight
        };
        RECT subtitleRect =
        {
            backgroundRect.left,
            subtitleCenterY - subtitleHeight,
            backgroundRect.right,
            subtitleCenterY + subtitleHeight
        };
        SetTextColor(hdc, RGB(45, 30, 16));
        DrawText(hdc, subtitleText.c_str(), -1, &shadowSubtitleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SetTextColor(hdc, RGB(255, 232, 178));
        DrawText(hdc, subtitleText.c_str(), -1, &subtitleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, oldFont);
        DeleteObject(subtitleFont);
        DeleteObject(titleFont);
        SetTextColor(hdc, RGB(0, 0, 0));
        return;
    }

    SetTextColor(hdc, RGB(245, 220, 150));
    const wchar_t* text = L"ACT START";
    if (actOverlayType == ActOverlayType::Victory)
    {
        text = L"VICTORY";
    }
    else if (actOverlayType == ActOverlayType::Defeat)
    {
        text = L"DEFEAT";
    }

    RECT textRect =
    {
        backgroundRect.left,
        backgroundRect.top + screenHeight / 2 - 54,
        backgroundRect.right,
        backgroundRect.top + screenHeight / 2 + 54
    };
    DrawText(hdc, text, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SetTextColor(hdc, RGB(0, 0, 0));
}

void BattleScene::DrawClashOverlay(HDC hdc)
{
    if (!isClashAnimating || !activeActionValid)
    {
        return;
    }

    BattleUnit* actor = GetActionUnit(activeAction.actorIsAlly, activeAction.actorIndex);
    BattleUnit* target = GetActionUnit(!activeAction.actorIsAlly, activeAction.targetIndex);
    if (actor == nullptr || target == nullptr)
    {
        return;
    }

    const bool isAreaAttack = activeAction.actorPageRuntime.IsAreaAttack();
    const bool showCombatFocus =
        !isAreaAttack &&
        (viewState != BattleViewState::MovingToClash || hasArrivedForActiveAction);
    if (showCombatFocus)
    {
        int screenWidth = backgroundRect.right - backgroundRect.left;
        int screenHeight = backgroundRect.bottom - backgroundRect.top;
        HDC dimDC = CreateCompatibleDC(hdc);
        HBITMAP dimBitmap = CreateCompatibleBitmap(hdc, screenWidth, screenHeight);
        HBITMAP oldDimBitmap = (HBITMAP)SelectObject(dimDC, dimBitmap);
        HBRUSH dimBrush = CreateSolidBrush(RGB(0, 0, 0));
        RECT dimRect = { 0, 0, screenWidth, screenHeight };
        FillRect(dimDC, &dimRect, dimBrush);

        BLENDFUNCTION blend{};
        blend.BlendOp = AC_SRC_OVER;
        blend.SourceConstantAlpha = 125;
        blend.AlphaFormat = 0;
        AlphaBlend(hdc, backgroundRect.left, backgroundRect.top, screenWidth, screenHeight,
            dimDC, 0, 0, screenWidth, screenHeight, blend);

        SelectObject(dimDC, oldDimBitmap);
        DeleteObject(dimBrush);
        DeleteObject(dimBitmap);
        DeleteDC(dimDC);

        HPEN focusPen = CreatePen(PS_SOLID, 2, RGB(80, 70, 55));
        HPEN oldFocusPen = (HPEN)SelectObject(hdc, focusPen);
        HBRUSH oldFocusBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
        for (int i = 0; i < 4; ++i)
        {
            Rectangle(hdc,
                backgroundRect.left + 18 + i * 8,
                backgroundRect.top + 18 + i * 8,
                backgroundRect.right - 18 - i * 8,
                backgroundRect.bottom - 18 - i * 8);
        }
        SelectObject(hdc, oldFocusBrush);
        SelectObject(hdc, oldFocusPen);
        DeleteObject(focusPen);

        bool cameraApplied = BeginBattleCamera(hdc);
        DrawUnitSprite(hdc, *actor);
        DrawUnitSprite(hdc, *target);
        EndBattleCamera(hdc, cameraApplied);
    }

    bool actorOnLeft = actor->position.x < target->position.x;
    int actorDisplayRoll = hasResolvedActionDice ? lastActorRoll : 0;
    int targetDisplayRoll = hasResolvedActionDice ? lastTargetRoll : 0;
    DrawBattlePagePopup(hdc, *actor, activeAction.actorPageRuntime,
        activeAction.actorDiceCursor, actorDisplayRoll, actorOnLeft);
    if (activeAction.isClash && !isAreaAttack)
    {
        DrawBattlePagePopup(hdc, *target, activeAction.targetPageRuntime,
            activeAction.targetDiceCursor, targetDisplayRoll, !actorOnLeft);
    }

    // Damage and resistance text must stay above both page popups.
    if (hasResolvedActionDice && hasStartedDiceMotion)
    {
        bool hitCameraApplied = BeginBattleCamera(hdc);
        const BattleUnit& damagedUnit = lastDamageOnActor ? *actor : *target;
        DrawDamagePopup(hdc, damagedUnit, lastDamage);
        DrawStaggerPopup(hdc);
        EndBattleCamera(hdc, hitCameraApplied);
    }
}

void BattleScene::DrawSpeedDice(HDC hdc, const BattleUnit& unit)
{
    if (unit.IsDead() || !unit.IsVisibleOnField())
    {
        return;
    }

    for (int slotIndex = 0; slotIndex < (int)unit.speedDiceSlots.size(); ++slotIndex)
    {
        const SpeedDiceSlot* slot = GetSpeedDiceSlot(unit, slotIndex);
        if (slot == nullptr || slot->speedValue <= 0)
        {
            continue;
        }

        const SpeedDiceLayout layout = GetSpeedDiceLayout(unit, slotIndex);
        const RECT dest = layout.visualRect;

        CImage* selectedDiceImage = nullptr;
        if (unit.character.team == Team::Ally)
        {
            selectedDiceImage = slot->hasPage ? allyDiceOnImage : allyDiceOffImage;
        }
        else
        {
            selectedDiceImage = slot->hasPage ? enemyDiceOnImage : enemyDiceOffImage;
        }
        if (selectedDiceImage == nullptr || selectedDiceImage->IsNull())
        {
            selectedDiceImage = unit.character.team == Team::Enemy ? enemySpeedDiceImage : speedDiceImage;
        }
        if (selectedDiceImage == nullptr || selectedDiceImage->IsNull())
        {
            selectedDiceImage = diceImage;
        }

        if (selectedDiceImage != nullptr && !selectedDiceImage->IsNull())
        {
            RECT sourceRect = resourceManager->GetOpaqueBounds(selectedDiceImage);
            if (sourceRect.right <= sourceRect.left ||
                sourceRect.bottom <= sourceRect.top)
            {
                sourceRect =
                {
                    0,
                    0,
                    selectedDiceImage->GetWidth(),
                    selectedDiceImage->GetHeight()
                };
            }
            Renderer::DrawImageClip(hdc, selectedDiceImage, sourceRect, dest);
        }
        else
        {
            Ellipse(hdc, dest.left, dest.top, dest.right, dest.bottom);
        }

        if (unit.character.team == Team::Enemy && selectedDiceImage == diceImage)
        {
            HPEN glowPen = CreatePen(PS_SOLID, 6, RGB(255, 70, 190));
            HPEN oldPen = (HPEN)SelectObject(hdc, glowPen);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Ellipse(hdc, dest.left - 4, dest.top - 4, dest.right + 4, dest.bottom + 4);
            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(glowPen);
        }

        SetBkMode(hdc, TRANSPARENT);
        if (unit.IsStaggered())
        {
            HPEN xGlowPen = CreatePen(PS_SOLID, 7, RGB(80, 0, 0));
            HPEN xPen = CreatePen(PS_SOLID, 4, RGB(255, 50, 45));
            HPEN oldPen = (HPEN)SelectObject(hdc, xGlowPen);
            MoveToEx(hdc, dest.left + 20, dest.top + 20, nullptr);
            LineTo(hdc, dest.right - 20, dest.bottom - 20);
            MoveToEx(hdc, dest.right - 20, dest.top + 20, nullptr);
            LineTo(hdc, dest.left + 20, dest.bottom - 20);
            SelectObject(hdc, xPen);
            MoveToEx(hdc, dest.left + 20, dest.top + 20, nullptr);
            LineTo(hdc, dest.right - 20, dest.bottom - 20);
            MoveToEx(hdc, dest.right - 20, dest.top + 20, nullptr);
            LineTo(hdc, dest.left + 20, dest.bottom - 20);
            SelectObject(hdc, oldPen);
            DeleteObject(xPen);
            DeleteObject(xGlowPen);
            continue;
        }

        if (unit.character.team == Team::Enemy && isEnemyIntentVisible &&
            visibleEnemyIntentIndex >= 0 && visibleEnemyIntentIndex < (int)enemies.size() &&
            &unit == &enemies[visibleEnemyIntentIndex] &&
            visibleEnemyIntentSlotIndex == slotIndex)
        {
            HPEN selectedPen = CreatePen(PS_SOLID, 4, RGB(255, 220, 90));
            HPEN oldPen = (HPEN)SelectObject(hdc, selectedPen);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Ellipse(hdc, dest.left - 4, dest.top - 4, dest.right + 4, dest.bottom + 4);
            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(selectedPen);
        }
        if (unit.character.team == Team::Ally &&
            visibleSpeedPageIsAlly &&
            isSpeedPagePopupVisible &&
            visibleSpeedPageUnitIndex >= 0 && visibleSpeedPageUnitIndex < (int)allies.size() &&
            &unit == &allies[visibleSpeedPageUnitIndex] &&
            visibleSpeedPageSlotIndex == slotIndex)
        {
            HPEN selectedPen = CreatePen(PS_SOLID, 4, RGB(255, 220, 90));
            HPEN oldPen = (HPEN)SelectObject(hdc, selectedPen);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Ellipse(hdc, dest.left - 4, dest.top - 4, dest.right + 4, dest.bottom + 4);
            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(selectedPen);
        }
        if (unit.character.team == Team::Ally &&
            isAllyHandVisible &&
            !allies.empty() &&
            &unit == &allies[0] &&
            selectedAllySlotIndex == slotIndex &&
            !isSpeedPagePopupVisible)
        {
            HPEN selectedPen = CreatePen(PS_SOLID, 3, RGB(255, 210, 70));
            HPEN oldPen = (HPEN)SelectObject(hdc, selectedPen);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Ellipse(hdc, dest.left - 2, dest.top - 2, dest.right + 2, dest.bottom + 2);
            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(selectedPen);
        }

        RECT numberRect =
        {
            (dest.left + dest.right) / 2 - 18,
            (dest.top + dest.bottom) / 2 - 17,
            (dest.left + dest.right) / 2 + 18,
            (dest.top + dest.bottom) / 2 + 17
        };
        DrawNumberImages(hdc, slot->speedValue, numberRect, 31);
    }
}

void BattleScene::DrawNumberImages(HDC hdc, int value, const RECT& rect, int maxDigitHeight)
{
    std::wstring text = std::to_wstring(value < 0 ? 0 : value);
    struct DigitDraw
    {
        CImage* image = nullptr;
        RECT source{};
        int sourceWidth = 0;
        int sourceHeight = 0;
        int width = 0;
    };
    std::vector<DigitDraw> digits;
    int totalWidth = 0;
    const int gap = 1;
    const int availableWidth = (std::max)(1, static_cast<int>(rect.right - rect.left));
    const int availableHeight = (std::max)(1, static_cast<int>(rect.bottom - rect.top));
    int digitHeight = (std::min)(maxDigitHeight, availableHeight);

    for (wchar_t ch : text)
    {
        int digit = ch - L'0';
        if (digit < 0 || digit > 9 || numberImages[digit] == nullptr || numberImages[digit]->IsNull())
        {
            return;
        }
        CImage* image = numberImages[digit];
        RECT resourceBounds = resourceManager->GetOpaqueBounds(image);
        Gdiplus::Rect opaqueBounds(
            resourceBounds.left,
            resourceBounds.top,
            resourceBounds.right - resourceBounds.left,
            resourceBounds.bottom - resourceBounds.top);
        if (opaqueBounds.Width <= 0 || opaqueBounds.Height <= 0)
        {
            opaqueBounds = Gdiplus::Rect(0, 0, image->GetWidth(), image->GetHeight());
        }

        int width = (std::max)(1, static_cast<int>(std::round(
            static_cast<double>(opaqueBounds.Width) * digitHeight / opaqueBounds.Height)));
        RECT source =
        {
            opaqueBounds.X,
            opaqueBounds.Y,
            opaqueBounds.X + opaqueBounds.Width,
            opaqueBounds.Y + opaqueBounds.Height
        };
        digits.push_back({ image, source, opaqueBounds.Width, opaqueBounds.Height, width });
        totalWidth += width;
    }
    if (digits.size() > 1)
    {
        totalWidth += ((int)digits.size() - 1) * gap;
    }

    if (totalWidth > availableWidth && totalWidth > 0)
    {
        double scale = (double)availableWidth / totalWidth;
        digitHeight = (std::max)(1, (int)std::round(digitHeight * scale));
        totalWidth = 0;
        for (DigitDraw& digit : digits)
        {
            digit.width = (std::max)(1, (int)std::round(
                (double)digit.sourceWidth * digitHeight / digit.sourceHeight));
            totalWidth += digit.width;
        }
        totalWidth += ((int)digits.size() - 1) * gap;
    }

    int x = rect.left + (availableWidth - totalWidth) / 2;
    int y = rect.top + (availableHeight - digitHeight) / 2;
    int savedDc = SaveDC(hdc);
    IntersectClipRect(hdc, rect.left, rect.top, rect.right, rect.bottom);
    for (const DigitDraw& digit : digits)
    {
        RECT digitRect = { x, y, x + digit.width, y + digitHeight };
        Renderer::DrawImageClip(hdc, digit.image, digit.source, digitRect);
        x += digit.width + gap;
    }
    RestoreDC(hdc, savedDc);
}

BattleScene::SpeedDiceLayout BattleScene::GetSpeedDiceLayout(
    const BattleUnit& unit,
    int slotIndex) const
{
    constexpr int visualSize = 40;
    constexpr int hitPadding = 6;
    const int slotStep = visualSize + 2;
    const int rowStep = visualSize + 3;
    const int maxPerRow = 5;
    const RECT bodyRect = GetBodyRect(unit);
    const int slotCount = (int)unit.speedDiceSlots.size();
    const int row = slotIndex / maxPerRow;
    const int column = slotIndex % maxPerRow;
    const int rowCount = (std::min)(maxPerRow, slotCount - row * maxPerRow);
    const int rowWidth = (std::max)(0, rowCount - 1) * slotStep;
    const int centerX =
        (bodyRect.left + bodyRect.right) / 2 +
        unit.speedDiceOffset.x -
        rowWidth / 2 +
        column * slotStep;
    const int top =
        bodyRect.top -
        22 -
        visualSize +
        unit.speedDiceOffset.y -
        row * rowStep;
    SpeedDiceLayout layout;
    layout.visualRect =
    {
        centerX - visualSize / 2,
        top,
        centerX + visualSize / 2,
        top + visualSize
    };
    layout.hitRect = layout.visualRect;
    InflateRect(&layout.hitRect, hitPadding, hitPadding);
    layout.center = { centerX, top + visualSize / 2 };
    return layout;
}

RECT BattleScene::GetSpeedDiceRect(const BattleUnit& unit, int slotIndex) const
{
    return GetSpeedDiceLayout(unit, slotIndex).visualRect;
}

Vec2 BattleScene::GetSpeedDiceCenter(const BattleUnit& unit) const
{
    return GetSpeedDiceCenter(unit, 0);
}

Vec2 BattleScene::GetPlayerSpeedDiceCenter() const
{
    const SpeedDiceSlot* slot = !allies.empty() ? GetSpeedDiceSlot(allies[0], selectedAllySlotIndex) : nullptr;
    if (!allies.empty() && slot != nullptr && slot->speedValue > 0)
    {
        return GetSpeedDiceCenter(allies[0], selectedAllySlotIndex);
    }

    if (!allies.empty())
    {
        return { allies[0].position.x, allies[0].position.y - 330 };
    }

    return { 0, 0 };
}

void BattleScene::DrawClashButton(HDC hdc)
{
    if (!isClashButtonHovered)
    {
        return;
    }

    if (battleFrameOnImage != nullptr && !battleFrameOnImage->IsNull())
    {
        return;
    }

    if (clashButtonImage != nullptr && !clashButtonImage->IsNull())
    {
        Renderer::DrawImage(hdc, clashButtonImage, clashButtonRect);
        return;
    }

    HBRUSH buttonBrush = CreateSolidBrush(RGB(38, 18, 18));
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, buttonBrush);
    HPEN buttonPen = CreatePen(PS_SOLID, 2, RGB(230, 190, 80));
    HPEN oldPen = (HPEN)SelectObject(hdc, buttonPen);

    RoundRect(hdc, clashButtonRect.left, clashButtonRect.top, clashButtonRect.right, clashButtonRect.bottom, 6, 6);
    MoveToEx(hdc, clashButtonRect.left + 12, clashButtonRect.bottom - 6, nullptr);
    LineTo(hdc, clashButtonRect.right - 12, clashButtonRect.bottom - 6);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 230, 140));
    DrawText(hdc, L"합 시작", -1, &clashButtonRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SetTextColor(hdc, RGB(0, 0, 0));

    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(buttonPen);
    DeleteObject(buttonBrush);
}

void BattleScene::DrawTargetArrow(HDC hdc)
{
    if (isTargeting && !isTargetLocked)
    {
        DrawArrow(hdc, arrowStart, arrowEnd, RGB(255, 145, 35), RGB(105, 35, 0));
        return;
    }

    if (isSpeedPagePopupVisible && visibleSpeedPageUnitIndex >= 0)
    {
        DrawSlotTargeting(
            hdc,
            visibleSpeedPageIsAlly,
            visibleSpeedPageUnitIndex,
            visibleSpeedPageSlotIndex);
        return;
    }

    if (hoveredAllyUnitIndex >= 0 && hoveredAllySlotIndex >= 0)
    {
        DrawSlotTargeting(hdc, true, hoveredAllyUnitIndex, hoveredAllySlotIndex);
        return;
    }

    if (isAllyHandVisible && isAllySlotExplicitlySelected && selectedAllySlotIndex >= 0)
    {
        DrawSlotTargeting(hdc, true, 0, selectedAllySlotIndex);
    }
}

void BattleScene::DrawSlotTargeting(HDC hdc, bool focusIsAlly, int unitIndex, int slotIndex)
{
    const COLORREF allyColor = RGB(255, 145, 35);
    const COLORREF allyGlow = RGB(105, 35, 0);
    const COLORREF enemyColor = RGB(255, 70, 190);
    const COLORREF enemyGlow = RGB(110, 0, 80);
    const COLORREF clashColor = RGB(255, 35, 35);
    const COLORREF clashGlow = RGB(120, 0, 0);

    if (focusIsAlly)
    {
        if (unitIndex < 0 || unitIndex >= (int)allies.size())
        {
            return;
        }

        const BattleUnit& ally = allies[unitIndex];
        const SpeedDiceSlot* allySlot = GetSpeedDiceSlot(ally, slotIndex);
        if (allySlot == nullptr)
        {
            return;
        }

        bool outgoingWasClash = false;
        if (allySlot->hasTarget &&
            allySlot->targetUnitIndex >= 0 && allySlot->targetUnitIndex < (int)enemies.size())
        {
            const BattleUnit& enemy = enemies[allySlot->targetUnitIndex];
            const SpeedDiceSlot* enemySlot = GetSpeedDiceSlot(enemy, allySlot->targetDiceIndex);
            if (enemySlot != nullptr)
            {
                outgoingWasClash =
                    enemySlot->hasTarget &&
                    enemySlot->targetUnitIndex == unitIndex &&
                    enemySlot->targetDiceIndex == slotIndex;
                DrawArrow(
                    hdc,
                    GetSpeedDiceCenter(ally, slotIndex),
                    GetSpeedDiceCenter(enemy, allySlot->targetDiceIndex),
                    outgoingWasClash ? clashColor : allyColor,
                    outgoingWasClash ? clashGlow : allyGlow,
                    outgoingWasClash);
            }
        }

        for (int enemyIndex = 0; enemyIndex < (int)enemies.size(); ++enemyIndex)
        {
            const BattleUnit& enemy = enemies[enemyIndex];
            for (int enemySlotIndex = 0; enemySlotIndex < (int)enemy.speedDiceSlots.size(); ++enemySlotIndex)
            {
                const SpeedDiceSlot& enemySlot = enemy.speedDiceSlots[enemySlotIndex];
                if (!enemySlot.hasTarget ||
                    enemySlot.targetUnitIndex != unitIndex ||
                    enemySlot.targetDiceIndex != slotIndex)
                {
                    continue;
                }
                if (outgoingWasClash &&
                    allySlot->targetUnitIndex == enemyIndex &&
                    allySlot->targetDiceIndex == enemySlotIndex)
                {
                    continue;
                }
                DrawArrow(
                    hdc,
                    GetSpeedDiceCenter(enemy, enemySlotIndex),
                    GetSpeedDiceCenter(ally, slotIndex),
                    enemyColor,
                    enemyGlow);
            }
        }
        return;
    }

    if (unitIndex < 0 || unitIndex >= (int)enemies.size())
    {
        return;
    }

    const BattleUnit& enemy = enemies[unitIndex];
    const SpeedDiceSlot* enemySlot = GetSpeedDiceSlot(enemy, slotIndex);
    if (enemySlot == nullptr)
    {
        return;
    }

    bool outgoingWasClash = false;
    if (enemySlot->hasTarget &&
        enemySlot->targetUnitIndex >= 0 && enemySlot->targetUnitIndex < (int)allies.size())
    {
        const BattleUnit& ally = allies[enemySlot->targetUnitIndex];
        const SpeedDiceSlot* allySlot = GetSpeedDiceSlot(ally, enemySlot->targetDiceIndex);
        if (allySlot != nullptr)
        {
            outgoingWasClash =
                allySlot->hasTarget &&
                allySlot->targetUnitIndex == unitIndex &&
                allySlot->targetDiceIndex == slotIndex;
            DrawArrow(
                hdc,
                GetSpeedDiceCenter(enemy, slotIndex),
                GetSpeedDiceCenter(ally, enemySlot->targetDiceIndex),
                outgoingWasClash ? clashColor : enemyColor,
                outgoingWasClash ? clashGlow : enemyGlow,
                outgoingWasClash);
        }
    }

    for (int allyIndex = 0; allyIndex < (int)allies.size(); ++allyIndex)
    {
        const BattleUnit& ally = allies[allyIndex];
        for (int allySlotIndex = 0; allySlotIndex < (int)ally.speedDiceSlots.size(); ++allySlotIndex)
        {
            const SpeedDiceSlot& allySlot = ally.speedDiceSlots[allySlotIndex];
            if (!allySlot.hasTarget ||
                allySlot.targetUnitIndex != unitIndex ||
                allySlot.targetDiceIndex != slotIndex)
            {
                continue;
            }
            if (outgoingWasClash &&
                enemySlot->targetUnitIndex == allyIndex &&
                enemySlot->targetDiceIndex == allySlotIndex)
            {
                continue;
            }
            DrawArrow(
                hdc,
                GetSpeedDiceCenter(ally, allySlotIndex),
                GetSpeedDiceCenter(enemy, slotIndex),
                allyColor,
                allyGlow);
        }
    }
}

void BattleScene::DrawArrow(
    HDC hdc,
    const Vec2& start,
    const Vec2& end,
    COLORREF color,
    COLORREF glowColor,
    bool bothEnds)
{
    int direction = end.x >= start.x ? 1 : -1;
    int controlOffsetX = 220 * direction;
    int archHeight = 130;

    POINT curve[4] =
    {
        { start.x, start.y },
        { start.x + controlOffsetX, start.y - archHeight },
        { end.x - controlOffsetX, end.y - archHeight },
        { end.x, end.y },
    };

    HPEN glowPen = CreatePen(PS_SOLID, 14, glowColor);
    HPEN arrowPen = CreatePen(PS_SOLID, 5, color);
    HPEN oldPen = (HPEN)SelectObject(hdc, glowPen);
    PolyBezier(hdc, curve, 4);
    SelectObject(hdc, arrowPen);
    PolyBezier(hdc, curve, 4);

    float angle = std::atan2((float)(end.y - curve[2].y), (float)(end.x - curve[2].x));
    float leftAngle = angle + 2.55f;
    float rightAngle = angle - 2.55f;
    const int headLength = 34;

    POINT head[3] =
    {
        { end.x, end.y },
        { end.x + (int)(std::cos(leftAngle) * headLength), end.y + (int)(std::sin(leftAngle) * headLength) },
        { end.x + (int)(std::cos(rightAngle) * headLength), end.y + (int)(std::sin(rightAngle) * headLength) },
    };

    HBRUSH headBrush = CreateSolidBrush(color);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, headBrush);
    Polygon(hdc, head, 3);
    if (bothEnds)
    {
        float startAngle = std::atan2(
            (float)(start.y - curve[1].y),
            (float)(start.x - curve[1].x));
        POINT startHead[3] =
        {
            { start.x, start.y },
            {
                start.x + (int)(std::cos(startAngle + 2.55f) * headLength),
                start.y + (int)(std::sin(startAngle + 2.55f) * headLength)
            },
            {
                start.x + (int)(std::cos(startAngle - 2.55f) * headLength),
                start.y + (int)(std::sin(startAngle - 2.55f) * headLength)
            },
        };
        Polygon(hdc, startHead, 3);
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(headBrush);
    DeleteObject(arrowPen);
    DeleteObject(glowPen);
}
