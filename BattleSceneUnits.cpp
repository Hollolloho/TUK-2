#include "BattleScene.h"
#include "ResourceManager.h"
#include "Renderer.h"
#include "BattleUnit.h"

#include <algorithm>
#include <cmath>
#include <gdiplus.h>
#include <memory>

namespace
{
    constexpr float kBattleSpriteScale = 0.55f;
    constexpr bool kUseDissolveDeath = true;
    constexpr float kImpactShakeDuration = 0.13f;

    float GetTargetBodyHeight(const BattleUnit& unit)
    {
        if (unit.enemyId == 4103) return 130.0f;
        if (unit.enemyId == 4101) return 112.0f;
        if (unit.enemyId == 4102) return 108.0f;
        if (unit.character.corePage.id == 2001) return 102.0f;
        return 96.0f;
    }

    float GetStandingBodyRatio(const BattleUnit& unit)
    {
        if (unit.enemyId == 4103) return 0.58f;
        if (unit.enemyId == 4101) return 0.82f;
        if (unit.enemyId == 4102) return 0.86f;
        return 1.0f;
    }

    struct MotionAnchorOffset
    {
        int corePageId;
        BattleUnitMotion motion;
        int normalX;
        int flippedX;
        int y;
    };

    constexpr MotionAnchorOffset kMotionAnchorOffsets[] =
    {
        // Tutorial Roland.
        { 1, BattleUnitMotion::Standing, 24, 24, 116 },
        { 1, BattleUnitMotion::Move, 35, 35, 106 },
        { 1, BattleUnitMotion::Slash, 48, 48, 100 },
        { 1, BattleUnitMotion::Penetrate, 98, 98, 97 },
        { 1, BattleUnitMotion::Hit, 26, 26, 97 },
        { 1, BattleUnitMotion::Guard, 33, 33, 113 },
        { 1, BattleUnitMotion::Evade, 22, 22, 106 },
        { 1, BattleUnitMotion::Damaged, 66, 66, 114 },

        // Pete.
        { 1001, BattleUnitMotion::Standing, 66, 32, 107 },
        { 1001, BattleUnitMotion::Move, 50, 16, 98 },
        { 1001, BattleUnitMotion::Slash, 17, -17, 107 },
        { 1001, BattleUnitMotion::Penetrate, 68, 34, 104 },
        { 1001, BattleUnitMotion::Hit, 35, 1, 110 },
        { 1001, BattleUnitMotion::Guard, 30, -4, 103 },
        { 1001, BattleUnitMotion::Evade, 24, -10, 106 },
        { 1001, BattleUnitMotion::Damaged, 24, -10, 100 },

        // Pete-art placeholders.
        { 1100, BattleUnitMotion::Standing, 66, 66, 107 },
        { 1100, BattleUnitMotion::Move, 50, 50, 98 },
        { 1100, BattleUnitMotion::Slash, 17, 17, 107 },
        { 1100, BattleUnitMotion::Penetrate, 68, 68, 104 },
        { 1100, BattleUnitMotion::Hit, 35, 35, 110 },
        { 1100, BattleUnitMotion::Guard, 30, 30, 103 },
        { 1100, BattleUnitMotion::Evade, 24, 24, 106 },
        { 1100, BattleUnitMotion::Damaged, 24, 24, 100 },

        // Mangchi.
        { 1003, BattleUnitMotion::Standing, 70, 32, 100 },
        { 1003, BattleUnitMotion::Move, 43, 5, 91 },
        { 1003, BattleUnitMotion::Slash, 17, -21, 95 },
        { 1003, BattleUnitMotion::Penetrate, 79, 41, 96 },
        { 1003, BattleUnitMotion::Hit, 29, -9, 99 },
        { 1003, BattleUnitMotion::Guard, 41, 3, 90 },
        { 1003, BattleUnitMotion::Evade, 44, 6, 101 },
        { 1003, BattleUnitMotion::Damaged, 62, 24, 101 },
    };

    bool TryGetMotionAnchorOffset(const BattleUnit& unit, Vec2& anchorOffset)
    {
        int profileId = unit.character.corePage.id;
        for (const MotionAnchorOffset& offset : kMotionAnchorOffsets)
        {
            if (offset.corePageId == profileId && offset.motion == unit.motion)
            {
                anchorOffset =
                {
                    unit.flipHorizontal ? offset.flippedX : offset.normalX,
                    offset.y
                };
                return true;
            }
        }
        return false;
    }

    SpriteMetric MakeMotionSpriteMetric(const SpriteMetric& standingMetric, RECT sourceRect)
    {
        SpriteMetric metric;
        metric.sourceRect = sourceRect;
        metric.width = (int)std::round((sourceRect.right - sourceRect.left) * kBattleSpriteScale);
        metric.height = (int)std::round((sourceRect.bottom - sourceRect.top) * kBattleSpriteScale);
        float standingPivotSourceX = standingMetric.sourceRect.left + standingMetric.pivotX / kBattleSpriteScale;
        float standingPivotSourceY = standingMetric.sourceRect.top + standingMetric.pivotY / kBattleSpriteScale;
        metric.pivotX = (int)std::round((standingPivotSourceX - sourceRect.left) * kBattleSpriteScale);
        metric.pivotY = (int)std::round((standingPivotSourceY - sourceRect.top) * kBattleSpriteScale);
        return metric;
    }

    SpriteMetric MakeAnchoredSpriteMetric(
        RECT sourceRect,
        float scale,
        int anchorSourceX,
        int anchorSourceY)
    {
        SpriteMetric metric;
        metric.sourceRect = sourceRect;
        metric.width = (int)std::round((sourceRect.right - sourceRect.left) * scale);
        metric.height = (int)std::round((sourceRect.bottom - sourceRect.top) * scale);
        metric.pivotX = (int)std::round((anchorSourceX - sourceRect.left) * scale);
        metric.pivotY = (int)std::round((anchorSourceY - sourceRect.top) * scale);
        return metric;
    }

    SpriteMetric MakeAlphaCroppedSpriteMetric(
        ResourceManager* resourceManager,
        CImage* image,
        float scale,
        int padding = 24)
    {
        if (resourceManager == nullptr || image == nullptr || image->IsNull())
        {
            return {};
        }

        RECT alphaBounds = resourceManager->GetOpaqueBounds(image);
        if (alphaBounds.right <= alphaBounds.left ||
            alphaBounds.bottom <= alphaBounds.top)
        {
            alphaBounds = { 0, 0, image->GetWidth(), image->GetHeight() };
        }

        RECT sourceRect =
        {
            (std::max)(0L, alphaBounds.left - padding),
            (std::max)(0L, alphaBounds.top - padding),
            (std::min)((LONG)image->GetWidth(), alphaBounds.right + padding),
            (std::min)((LONG)image->GetHeight(), alphaBounds.bottom + padding)
        };
        const int pivotOriginalX = (alphaBounds.left + alphaBounds.right - 1) / 2;
        const int pivotOriginalY = alphaBounds.bottom - 1;
        return MakeAnchoredSpriteMetric(
            sourceRect,
            scale,
            pivotOriginalX,
            pivotOriginalY);
    }
}

void BattleScene::DrawUnit(HDC hdc, const BattleUnit& unit, int x, int y)
{
    RECT panel = { x, y, x + 238, y + 62 };

    HBRUSH panelBrush = CreateSolidBrush(RGB(18, 16, 15));
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, panelBrush);
    HPEN borderPen = CreatePen(PS_SOLID, 1, unit.character.team == Team::Ally ? RGB(210, 170, 75) : RGB(190, 55, 145));
    HPEN oldPen = (HPEN)SelectObject(hdc, borderPen);
    Rectangle(hdc, panel.left, panel.top, panel.right, panel.bottom);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(235, 220, 185));
    RECT nameRect = { x + 12, y + 4, x + 160, y + 23 };
    DrawText(hdc, unit.character.name.c_str(), -1, &nameRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    std::wstring emotionText = L"E" + std::to_wstring(unit.emotionLevel) + L"  " +
        std::to_wstring(unit.emotionCoins);
    RECT emotionRect = { x + 164, y + 4, x + 224, y + 23 };
    SetTextColor(hdc, RGB(235, 190, 90));
    DrawText(hdc, emotionText.c_str(), -1, &emotionRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    RECT hpBar = { x + 50, y + 27, x + 222, y + 38 };
    DrawBar(hdc, hpBar, unit.hp, unit.maxHp, RGB(185, 20, 30), RGB(38, 22, 24));
    RECT staggerBar = { x + 50, y + 45, x + 222, y + 56 };
    DrawBar(hdc, staggerBar, unit.stagger, unit.maxStagger, RGB(235, 170, 55), RGB(42, 32, 18));

    SetTextColor(hdc, RGB(235, 215, 185));
    TextOut(hdc, x + 12, y + 25, L"HP", 2);

    std::wstring hpText = std::to_wstring(unit.hp) + L"/" + std::to_wstring(unit.maxHp);
    RECT hpTextRect = { hpBar.left, hpBar.top - 2, hpBar.right - 4, hpBar.bottom + 3 };
    DrawText(hdc, hpText.c_str(), -1, &hpTextRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    TextOut(hdc, x + 12, y + 43, L"SR", 2);

    if (unit.IsStaggered() && !unit.IsDead())
    {
        RECT staggerTextRect = { staggerBar.left, staggerBar.top - 2, staggerBar.right - 4, staggerBar.bottom + 3 };
        SetTextColor(hdc, RGB(255, 220, 90));
        DrawText(hdc, L"흐트러짐", -1, &staggerTextRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }
    else
    {
        std::wstring staggerText = std::to_wstring(unit.stagger) + L"/" + std::to_wstring(unit.maxStagger);
        RECT staggerTextRect = { staggerBar.left, staggerBar.top - 2, staggerBar.right - 4, staggerBar.bottom + 3 };
        SetTextColor(hdc, RGB(245, 225, 170));
        DrawText(hdc, staggerText.c_str(), -1, &staggerTextRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }

    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(borderPen);
    DeleteObject(panelBrush);
}

void BattleScene::DrawUnitBase(HDC hdc, const BattleUnit& unit)
{
    if (!unit.IsVisibleOnField() || (unit.IsDead() && unit.deathTimer >= 0.14f))
    {
        return;
    }

    CImage* baseImage = unit.character.team == Team::Ally ? hpBaseAllyImage : hpBaseEnemyImage;
    if (baseImage == nullptr || baseImage->IsNull())
    {
        return;
    }

    const int baseWidth = 96;
    const int baseHeight = 47;
    int baseYOffset = 26;
    if (unit.character.name == L"망치")
    {
        baseYOffset += 8;
    }

    RECT dest =
    {
        unit.position.x - baseWidth / 2,
        unit.position.y - baseYOffset,
        unit.position.x + baseWidth / 2,
        unit.position.y - baseYOffset + baseHeight
    };
    Renderer::DrawImage(hdc, baseImage, dest);

    HPEN outlinePen = CreatePen(PS_SOLID, 2, unit.character.team == Team::Ally ? RGB(220, 185, 70) : RGB(220, 55, 180));
    HPEN oldPen = (HPEN)SelectObject(hdc, outlinePen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Ellipse(hdc, dest.left + 12, dest.top + 10, dest.right - 12, dest.bottom - 5);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(outlinePen);
}

void BattleScene::DrawUnitSprite(HDC hdc, const BattleUnit& unit)
{
    if (!unit.IsVisibleOnField())
    {
        return;
    }

    CImage* image = GetMotionImage(unit);
    if (image == nullptr || image->IsNull())
    {
        return;
    }

    SpriteMetric sprite = GetMotionSpriteMetric(unit, image);
    RECT src = sprite.sourceRect;
    if (src.right <= src.left || src.bottom <= src.top)
    {
        src = { 0, 0, image->GetWidth(), image->GetHeight() };
    }
    RECT dest = GetSpriteDrawRect(unit, image);
    auto drawSprite = [&](const RECT& sourceRect, const RECT& destinationRect)
        {
            const int destWidth = destinationRect.right - destinationRect.left;
            const int destHeight = destinationRect.bottom - destinationRect.top;
            const int sourceWidth = sourceRect.right - sourceRect.left;
            const int sourceHeight = sourceRect.bottom - sourceRect.top;
            if (destWidth <= 0 || destHeight <= 0 || sourceWidth <= 0 || sourceHeight <= 0)
            {
                return;
            }

            if (unit.flipHorizontal)
            {
                Gdiplus::Bitmap* mirrored = Renderer::GetMirroredSprite(
                    image,
                    sourceRect,
                    destWidth,
                    destHeight);
                if (mirrored == nullptr)
                {
                    Renderer::DrawImageClip(hdc, image, sourceRect, destinationRect);
                    return;
                }

                Gdiplus::Graphics graphics(hdc);
                graphics.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
                graphics.SetCompositingQuality(Gdiplus::CompositingQualityHighSpeed);
                graphics.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
                graphics.DrawImage(
                    mirrored,
                    Gdiplus::Rect(
                        destinationRect.left,
                        destinationRect.top,
                        destWidth,
                        destHeight));
            }
            else
            {
                Renderer::DrawImageClip(hdc, image, sourceRect, destinationRect);
            }
        };
    if (kUseDissolveDeath && unit.isDeathAnimating && unit.deathTimer > 0.10f)
    {
        constexpr int stripCount = 12;
        float progress = std::clamp((unit.deathTimer - 0.10f) / 0.58f, 0.0f, 1.0f);
        int srcHeight = src.bottom - src.top;
        int destHeight = dest.bottom - dest.top;

        for (int strip = 0; strip < stripCount; ++strip)
        {
            float disappearPoint = 0.28f + ((strip * 7) % stripCount) / (float)stripCount * 0.72f;
            if (progress >= disappearPoint)
            {
                continue;
            }

            int srcTop = src.top + srcHeight * strip / stripCount;
            int srcBottom = src.top + srcHeight * (strip + 1) / stripCount;
            int destTop = dest.top + destHeight * strip / stripCount;
            int destBottom = dest.top + destHeight * (strip + 1) / stripCount;
            int direction = strip % 2 == 0 ? -1 : 1;
            int driftX = direction * (int)(progress * (12.0f + strip * 1.7f));
            int driftY = -(int)(progress * (3.0f + (strip % 4) * 2.0f));

            RECT stripSource = { src.left, srcTop, src.right, srcBottom };
            RECT stripDest =
            {
                dest.left + driftX,
                destTop + driftY,
                dest.right + driftX,
                destBottom + driftY
            };
            drawSprite(stripSource, stripDest);
        }

        HBRUSH particleBrush = CreateSolidBrush(RGB(18, 16, 18));
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, particleBrush);
        int centerX = (dest.left + dest.right) / 2;
        for (int particle = 0; particle < 10; ++particle)
        {
            float threshold = 0.18f + particle * 0.055f;
            if (progress < threshold || progress > threshold + 0.42f)
            {
                continue;
            }

            int direction = particle % 2 == 0 ? -1 : 1;
            int px = centerX + direction * (18 + particle * 5) +
                direction * (int)(progress * 34.0f);
            int py = dest.top + (particle * 29) % (std::max)(1, destHeight) -
                (int)(progress * 24.0f);
            int size = 3 + particle % 4;
            RECT particleRect = { px, py, px + size, py + size };
            FillRect(hdc, &particleRect, particleBrush);
        }
        SelectObject(hdc, oldBrush);
        DeleteObject(particleBrush);
        return;
    }

    drawSprite(src, dest);
}

void BattleScene::DrawUnitBattleHud(HDC hdc, const BattleUnit& unit)
{
    if (unit.IsDead())
    {
        return;
    }

    constexpr int maxDicePerRow = 5;
    RECT diceRect = GetSpeedDiceRect(unit);
    int diceRows =
        ((int)unit.speedDiceSlots.size() + maxDicePerRow - 1) / maxDicePerRow;
    int speedGroupTop =
        diceRect.top - (std::max)(0, diceRows - 1) * (40 + 3);
    RECT bodyRect = GetBodyRect(unit);
    int centerX =
        (bodyRect.left + bodyRect.right) / 2 + unit.speedDiceOffset.x;
    int pipSize = 7;
    int gap = 1;
    int rowGap = 2;
    constexpr int maxPerRow = 5;
    int rowCountTotal = (unit.maxLight + maxPerRow - 1) / maxPerRow;
    int baseY = speedGroupTop - pipSize - 3 -
        (std::max)(0, rowCountTotal - 1) * (pipSize + rowGap);

    HPEN outlinePen = CreatePen(PS_SOLID, 1, RGB(240, 210, 95));
    HPEN emptyPen = CreatePen(PS_SOLID, 1, RGB(80, 65, 45));
    HBRUSH filledBrush = CreateSolidBrush(RGB(255, 225, 95));
    HBRUSH emptyBrush = CreateSolidBrush(RGB(25, 22, 18));
    HPEN oldPen = (HPEN)SelectObject(hdc, outlinePen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, filledBrush);

    for (int i = 0; i < unit.maxLight; ++i)
    {
        int row = i / maxPerRow;
        int column = i % maxPerRow;
        int rowCount = (std::min)(maxPerRow, unit.maxLight - row * maxPerRow);
        int rowWidth = rowCount * pipSize + (std::max)(0, rowCount - 1) * gap;
        int x = centerX - rowWidth / 2 + column * (pipSize + gap);
        int y = baseY + row * (pipSize + rowGap);
        POINT diamond[4] =
        {
            { x + pipSize / 2, y },
            { x + pipSize, y + pipSize / 2 },
            { x + pipSize / 2, y + pipSize },
            { x, y + pipSize / 2 },
        };

        SelectObject(hdc, i < unit.light ? outlinePen : emptyPen);
        SelectObject(hdc, i < unit.light ? filledBrush : emptyBrush);
        Polygon(hdc, diamond, 4);
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(emptyBrush);
    DeleteObject(filledBrush);
    DeleteObject(emptyPen);
    DeleteObject(outlinePen);
}

void BattleScene::DrawDebugOverlay(HDC hdc)
{
    if (!isDebugOverlayVisible)
    {
        return;
    }

    for (const BattleUnit& enemy : enemies)
    {
        DrawUnitDebugOverlay(hdc, enemy);
    }
    for (const BattleUnit& ally : allies)
    {
        DrawUnitDebugOverlay(hdc, ally);
    }

    int blackSilenceDebugY = 118;
    for (const BattleUnit& ally : allies)
    {
        if (ally.character.corePage.id != 2001)
        {
            continue;
        }
        std::wstring blackSilenceText =
            L"검은침묵 stack=" + std::to_wstring(ally.blackSilenceUseStack) +
            L" | Furioso " +
            std::to_wstring(ally.usedBlackSilencePageIds.size()) + L"/9";
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(180, 220, 255));
        TextOutW(
            hdc,
            28,
            blackSilenceDebugY,
            blackSilenceText.c_str(),
            (int)blackSilenceText.size());
        blackSilenceDebugY += 20;
    }

    if (stagePreset == BattleStagePreset::XiaoEgo)
    {
        const float frameDuration =
            cinematic.totalFrames > 0 ? cinematic.duration / cinematic.totalFrames : cinematic.duration;
        const int frameIndex = cinematic.playing
            ? (std::min)(
                cinematic.totalFrames - 1,
                frameDuration > 0.0f ? (int)(cinematic.elapsed / frameDuration) : 0)
            : -1;
        const wchar_t* phaseText =
            xiaoPhase == XiaoBattlePhase::Phase2_XiaoEgo ? L"Phase 2" : L"Phase 1";
        std::wstring debugText =
            L"Stage 4 | Xiao " + std::wstring(phaseText) +
            L" | turn=" + std::to_wstring(turn) +
            L" | cinematic=" + (cinematic.playing ? L"ON" : L"OFF") +
            L" | frame=" + std::to_wstring(frameIndex) +
            L" | damage=" + (cinematic.damageApplied ? L"YES" : L"NO");
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 220, 120));
        TextOutW(hdc, 28, 138, debugText.c_str(), (int)debugText.size());

        int debugY = 160;
        for (const BattleUnit& enemy : enemies)
        {
            std::wstring enemyText =
                L"enemyId=" + std::to_wstring(enemy.enemyId) +
                L" dice=" + std::to_wstring(enemy.speedDiceSlots.size()) +
                ((enemy.enemyId == 4103 && turn % 2 == 1) ? L" | 포뢰 발동" : L"");
            TextOutW(hdc, 28, debugY, enemyText.c_str(), (int)enemyText.size());
            debugY += 20;
            for (int slotIndex = 0;
                slotIndex < (int)enemy.speedDiceSlots.size();
                ++slotIndex)
            {
                const SpeedDiceSlot& slot = enemy.speedDiceSlots[slotIndex];
                std::wstring slotText =
                    L"  slot" + std::to_wstring(slotIndex) + L": " +
                    (slot.hasPage ? slot.equippedPage.name : L"(빈 슬롯)");
                TextOutW(hdc, 28, debugY, slotText.c_str(), (int)slotText.size());
                debugY += 18;
            }
        }
    }
}

void BattleScene::DrawUnitDebugOverlay(HDC hdc, const BattleUnit& unit)
{
    CImage* image = GetMotionImage(unit);
    if (image == nullptr || image->IsNull())
    {
        return;
    }

    SpriteMetric sprite = GetMotionSpriteMetric(unit, image);
    RECT src = sprite.sourceRect;
    if (src.right <= src.left || src.bottom <= src.top)
    {
        src = { 0, 0, image->GetWidth(), image->GetHeight() };
    }
    RECT spriteRect = GetSpriteDrawRect(unit, image);
    SpriteRenderMeta meta = GetSpriteRenderMeta(unit, image);
    const int visibleLeftInSource = unit.flipHorizontal
        ? meta.sourceRect.right - meta.visibleBounds.right
        : meta.visibleBounds.left - meta.sourceRect.left;
    const int visibleRightInSource = unit.flipHorizontal
        ? meta.sourceRect.right - meta.visibleBounds.left
        : meta.visibleBounds.right - meta.sourceRect.left;
    RECT visibleRect =
    {
        spriteRect.left + (int)std::lround(visibleLeftInSource * meta.scale),
        spriteRect.top + (int)std::lround(
            (meta.visibleBounds.top - meta.sourceRect.top) * meta.scale),
        spriteRect.left + (int)std::lround(visibleRightInSource * meta.scale),
        spriteRect.top + (int)std::lround(
            (meta.visibleBounds.bottom - meta.sourceRect.top) * meta.scale)
    };
    RECT bodyRect = GetBodyRect(unit);
    int pipSize = 7;
    int gap = 1;
    constexpr int pipRowGap = 2;
    constexpr int maxPipsPerRow = 5;
    int firstPipRowCount = (std::min)(maxPipsPerRow, unit.maxLight);
    int pipTotalWidth =
        firstPipRowCount * pipSize + (std::max)(0, firstPipRowCount - 1) * gap;
    RECT firstDiceRect = GetSpeedDiceRect(unit, 0);
    LONG groupVisualTop = firstDiceRect.top;
    LONG groupVisualLeft = firstDiceRect.left;
    LONG groupVisualRight = firstDiceRect.right;
    for (int slotIndex = 1; slotIndex < (int)unit.speedDiceSlots.size(); ++slotIndex)
    {
        const RECT visualRect = GetSpeedDiceRect(unit, slotIndex);
        groupVisualTop = (std::min)(groupVisualTop, visualRect.top);
        groupVisualLeft = (std::min)(groupVisualLeft, visualRect.left);
        groupVisualRight = (std::max)(groupVisualRight, visualRect.right);
    }
    int pipCenterX = (int)((groupVisualLeft + groupVisualRight) / 2);
    int pipRows = (unit.maxLight + maxPipsPerRow - 1) / maxPipsPerRow;
    int pipY = groupVisualTop - pipSize - 3 -
        (std::max)(0, pipRows - 1) * (pipSize + pipRowGap);
    RECT pipRect =
    {
        pipCenterX - pipTotalWidth / 2,
        pipY,
        pipCenterX + pipTotalWidth / 2,
        groupVisualTop - 3
    };

    HPEN spritePen = CreatePen(PS_SOLID, 2, RGB(0, 255, 0));
    HPEN diceHitPen = CreatePen(PS_SOLID, 1, RGB(105, 45, 120));
    HPEN diceVisualPen = CreatePen(PS_SOLID, 2, RGB(255, 220, 70));
    HPEN pipPen = CreatePen(PS_SOLID, 2, RGB(255, 230, 0));
    HPEN footPen = CreatePen(PS_SOLID, 2, RGB(0, 210, 255));
    HPEN visiblePen = CreatePen(PS_SOLID, 2, RGB(255, 120, 20));
    HPEN anchorPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    HPEN oldPen = (HPEN)SelectObject(hdc, spritePen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

    Rectangle(hdc, spriteRect.left, spriteRect.top, spriteRect.right, spriteRect.bottom);
    SelectObject(hdc, visiblePen);
    Rectangle(hdc, visibleRect.left, visibleRect.top, visibleRect.right, visibleRect.bottom);
    SelectObject(hdc, spritePen);
    Rectangle(hdc, bodyRect.left, bodyRect.top, bodyRect.right, bodyRect.bottom);
    for (int slotIndex = 0; slotIndex < (int)unit.speedDiceSlots.size(); ++slotIndex)
    {
        const SpeedDiceLayout layout = GetSpeedDiceLayout(unit, slotIndex);
        SelectObject(hdc, diceHitPen);
        Rectangle(
            hdc,
            layout.hitRect.left,
            layout.hitRect.top,
            layout.hitRect.right,
            layout.hitRect.bottom);
        SelectObject(hdc, diceVisualPen);
        Rectangle(
            hdc,
            layout.visualRect.left,
            layout.visualRect.top,
            layout.visualRect.right,
            layout.visualRect.bottom);
    }
    SelectObject(hdc, pipPen);
    Rectangle(hdc, pipRect.left, pipRect.top, pipRect.right, pipRect.bottom);
    Ellipse(
        hdc,
        pipCenterX - 3,
        pipRect.bottom - 3,
        pipCenterX + 3,
        pipRect.bottom + 3);
    SelectObject(hdc, footPen);
    MoveToEx(hdc, unit.position.x - 14, unit.position.y, nullptr);
    LineTo(hdc, unit.position.x + 14, unit.position.y);
    MoveToEx(hdc, unit.position.x, unit.position.y - 14, nullptr);
    LineTo(hdc, unit.position.x, unit.position.y + 14);
    SelectObject(hdc, anchorPen);
    Ellipse(
        hdc,
        unit.worldX + meta.offsetX - 5,
        unit.worldY + meta.offsetY - 5,
        unit.worldX + meta.offsetX + 5,
        unit.worldY + meta.offsetY + 5);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(0, 255, 0));
    const SpeedDiceLayout firstDiceLayout = GetSpeedDiceLayout(unit, 0);
    std::wstring scaleText = std::to_wstring(meta.scale);
    if (scaleText.size() > 4)
    {
        scaleText.resize(4);
    }
    std::wstring label =
        unit.character.name +
        L" scale=" + scaleText +
        L" targetH=" + std::to_wstring((int)GetTargetBodyHeight(unit)) +
        L" hit=(" + std::to_wstring(firstDiceLayout.hitRect.left) + L"," +
        std::to_wstring(firstDiceLayout.hitRect.top) + L")" +
        L" visual=(" + std::to_wstring(firstDiceLayout.visualRect.left) + L"," +
        std::to_wstring(firstDiceLayout.visualRect.top) + L")";
    TextOut(hdc, bodyRect.left, bodyRect.top - 18, label.c_str(), (int)label.length());

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(anchorPen);
    DeleteObject(visiblePen);
    DeleteObject(footPen);
    DeleteObject(pipPen);
    DeleteObject(diceVisualPen);
    DeleteObject(diceHitPen);
    DeleteObject(spritePen);
}

bool BattleScene::BeginBattleCamera(HDC hdc)
{
    if (!isClashAnimating || isReturningToHome ||
        (activeActionValid && activeAction.actorPageRuntime.IsAreaAttack()))
    {
        return false;
    }

    Vec2 focus = GetBattleCameraFocus();
    float zoom = GetBattleCameraZoom();
    float shakeX = 0.0f;
    float shakeY = 0.0f;
    if (hasResolvedActionDice || viewState == BattleViewState::PlayingMotion)
    {
        float shakeAge = clashTimer > hitEffectStartTime ? clashTimer - hitEffectStartTime : 0.0f;
        float shakeFade = 1.0f - shakeAge / kImpactShakeDuration;
        if (shakeFade < 0.0f)
        {
            shakeFade = 0.0f;
        }
        float baseStrength = 0.0f;
        if (lastDamage > 0)
        {
            baseStrength = lastHitWasHeavy ? 9.0f : 5.0f;
        }
        else if (lastActorFaceType == DiceFaceType::Block ||
            lastTargetFaceType == DiceFaceType::Block)
        {
            baseStrength = 3.0f;
        }
        float strength = baseStrength * shakeFade;
        shakeX = std::sin(shakeAge * 220.0f) * strength;
        shakeY = std::cos(shakeAge * 190.0f) * strength * 0.45f;
    }
    int oldMode = SetGraphicsMode(hdc, GM_ADVANCED);
    if (oldMode == 0)
    {
        return false;
    }

    XFORM transform{};
    transform.eM11 = zoom;
    transform.eM12 = 0.0f;
    transform.eM21 = 0.0f;
    transform.eM22 = zoom;
    float viewportCenterX = (backgroundRect.left + backgroundRect.right) * 0.5f;
    float viewportCenterY = (backgroundRect.top + backgroundRect.bottom) * 0.5f;
    transform.eDx = viewportCenterX - (float)focus.x * zoom + shakeX;
    transform.eDy = viewportCenterY - (float)focus.y * zoom + shakeY;

    if (!SetWorldTransform(hdc, &transform))
    {
        SetGraphicsMode(hdc, oldMode);
        return false;
    }

    return true;
}

void BattleScene::EndBattleCamera(HDC hdc, bool cameraApplied)
{
    if (!cameraApplied)
    {
        return;
    }

    ModifyWorldTransform(hdc, nullptr, MWT_IDENTITY);
    SetGraphicsMode(hdc, GM_COMPATIBLE);
}

Vec2 BattleScene::GetBattleCameraFocus() const
{
    if (activeActionValid)
    {
        const std::vector<BattleUnit>& actorUnits = activeAction.actorIsAlly ? allies : enemies;
        const std::vector<BattleUnit>& targetUnits = activeAction.actorIsAlly ? enemies : allies;
        if (activeAction.actorIndex >= 0 && activeAction.actorIndex < (int)actorUnits.size() &&
            activeAction.targetIndex >= 0 && activeAction.targetIndex < (int)targetUnits.size())
        {
            const BattleUnit& actor = actorUnits[activeAction.actorIndex];
            const BattleUnit& target = targetUnits[activeAction.targetIndex];
            int focusX = (actor.position.x + target.position.x) / 2;
            int focusY = (actor.position.y + target.position.y) / 2;
            return
            {
                focusX,
                focusY - 88
            };
        }
    }

    return
    {
        (backgroundRect.left + backgroundRect.right) / 2,
        (backgroundRect.top + backgroundRect.bottom) / 2
    };
}

float BattleScene::GetBattleCameraZoom() const
{
    float desiredZoom = activeActionValid && activeAction.isClash ? 1.72f : 1.62f;
    if (hasResolvedActionDice || viewState == BattleViewState::PlayingMotion)
    {
        desiredZoom = activeActionValid && activeAction.isClash ? 2.05f : 1.92f;
    }
    if (!activeActionValid)
    {
        return desiredZoom;
    }

    const std::vector<BattleUnit>& actorUnits = activeAction.actorIsAlly ? allies : enemies;
    const std::vector<BattleUnit>& targetUnits = activeAction.actorIsAlly ? enemies : allies;
    if (activeAction.actorIndex < 0 || activeAction.actorIndex >= (int)actorUnits.size() ||
        activeAction.targetIndex < 0 || activeAction.targetIndex >= (int)targetUnits.size())
    {
        return desiredZoom;
    }

    const BattleUnit& actor = actorUnits[activeAction.actorIndex];
    const BattleUnit& target = targetUnits[activeAction.targetIndex];
    RECT actorRect = GetSpriteDrawRect(actor, actor.standingImage);
    RECT targetRect = GetSpriteDrawRect(target, target.standingImage);
    RECT combatBounds =
    {
        (std::min)(actorRect.left, targetRect.left) - 70,
        (std::min)(actorRect.top, targetRect.top) - 70,
        (std::max)(actorRect.right, targetRect.right) + 70,
        (std::max)(actorRect.bottom, targetRect.bottom) + 70
    };

    float contentWidth = (float)(std::max)(1L, combatBounds.right - combatBounds.left);
    float contentHeight = (float)(std::max)(1L, combatBounds.bottom - combatBounds.top);
    float availableWidth = (float)(std::max)(1L, backgroundRect.right - backgroundRect.left - 160);
    float availableHeight = (float)(std::max)(1L, backgroundRect.bottom - backgroundRect.top - 180);
    float fittingZoom = (std::min)(availableWidth / contentWidth, availableHeight / contentHeight);
    return (std::max)(1.0f, (std::min)(desiredZoom, fittingZoom));
}

CImage* BattleScene::GetMotionImage(const BattleUnit& unit) const
{
    switch (unit.motion)
    {
    case BattleUnitMotion::Move:
        return unit.moveImage != nullptr ? unit.moveImage : unit.standingImage;
    case BattleUnitMotion::Slash:
        return unit.slashImage != nullptr ? unit.slashImage : unit.standingImage;
    case BattleUnitMotion::Penetrate:
        return unit.penetrateImage != nullptr ? unit.penetrateImage : unit.standingImage;
    case BattleUnitMotion::Hit:
        return unit.hitImage != nullptr ? unit.hitImage : unit.standingImage;
    case BattleUnitMotion::Guard:
        return unit.guardImage != nullptr ? unit.guardImage : unit.standingImage;
    case BattleUnitMotion::Evade:
        return unit.evadeImage != nullptr ? unit.evadeImage : unit.standingImage;
    case BattleUnitMotion::Damaged:
        return unit.damagedImage != nullptr ? unit.damagedImage : unit.standingImage;
    case BattleUnitMotion::BlackSilenceS1:
    case BattleUnitMotion::BlackSilenceS2:
    case BattleUnitMotion::BlackSilenceS3:
    case BattleUnitMotion::BlackSilenceS4:
    case BattleUnitMotion::BlackSilenceS5:
    case BattleUnitMotion::BlackSilenceS6:
    case BattleUnitMotion::BlackSilenceS7:
    case BattleUnitMotion::BlackSilenceS8:
    case BattleUnitMotion::BlackSilenceS9:
    case BattleUnitMotion::BlackSilenceS10:
    case BattleUnitMotion::BlackSilenceS11:
    case BattleUnitMotion::BlackSilenceS12:
    case BattleUnitMotion::BlackSilenceS13:
    case BattleUnitMotion::BlackSilenceS14:
    case BattleUnitMotion::BlackSilenceS15:
    {
        int index = (int)unit.motion - (int)BattleUnitMotion::BlackSilenceS1 + 1;
        if (index >= 1 && index <= 15 && unit.blackSilenceMotionImages[index] != nullptr)
        {
            return unit.blackSilenceMotionImages[index];
        }
        return unit.slashImage != nullptr ? unit.slashImage : unit.standingImage;
    }
    default:
        return unit.standingImage;
    }
}

SpriteMetric BattleScene::GetMotionSpriteMetric(const BattleUnit& unit, CImage* image) const
{
    if (image != nullptr && !image->IsNull() && unit.character.corePage.id == 2001)
    {
        constexpr float standingHeight = 102.0f;
        RECT standingBounds = resourceManager->GetOpaqueBounds(unit.standingImage);
        int standingSourceHeight = standingBounds.bottom - standingBounds.top;
        if (standingSourceHeight <= 0 && unit.standingImage != nullptr)
        {
            standingBounds = { 0, 0, unit.standingImage->GetWidth(), unit.standingImage->GetHeight() };
            standingSourceHeight = standingBounds.bottom - standingBounds.top;
        }
        if (standingSourceHeight <= 0)
        {
            return unit.standingSprite;
        }
        float blackSilenceScale = standingHeight / standingSourceHeight;
        return MakeAlphaCroppedSpriteMetric(
            resourceManager,
            image,
            blackSilenceScale);
    }

    if (image == nullptr || image->IsNull())
    {
        return unit.standingSprite;
    }

    if (unit.standingImage == resourceManager->GetImage(L"ketherlibrarian.standing"))
    {
        RECT standingBounds = resourceManager->GetOpaqueBounds(unit.standingImage);
        const int standingHeight = standingBounds.bottom - standingBounds.top;
        const float scale = standingHeight > 0
            ? 96.0f / standingHeight
            : kBattleSpriteScale;
        return MakeAlphaCroppedSpriteMetric(resourceManager, image, scale);
    }

    if (unit.character.corePage.id >= 1101 && unit.character.corePage.id <= 1103)
    {
        RECT standingBounds = resourceManager->GetOpaqueBounds(unit.standingImage);
        if (standingBounds.right <= standingBounds.left ||
            standingBounds.bottom <= standingBounds.top)
        {
            standingBounds = { 0, 0, unit.standingImage->GetWidth(), unit.standingImage->GetHeight() };
        }
        const int standingHeight = standingBounds.bottom - standingBounds.top;
        const float bodySourceHeight =
            standingHeight * GetStandingBodyRatio(unit);
        const float scale = bodySourceHeight > 0.0f
            ? GetTargetBodyHeight(unit) / bodySourceHeight
            : kBattleSpriteScale;
        return MakeAlphaCroppedSpriteMetric(
            resourceManager,
            image,
            scale);
    }

    if (unit.character.corePage.id == 4001)
    {
        constexpr float indexUnitScale = 96.0f / 415.0f;
        constexpr int anchorX = 597;
        constexpr int anchorY = 650;
        if (image == unit.standingImage) { return unit.standingSprite; }
        if (image == unit.damagedImage) { return MakeAnchoredSpriteMetric({ 429, 233, 734, 670 }, indexUnitScale, anchorX, anchorY); }
        if (image == unit.evadeImage) { return MakeAnchoredSpriteMetric({ 263, 232, 700, 667 }, indexUnitScale, anchorX, anchorY); }
        if (image == unit.guardImage) { return MakeAnchoredSpriteMetric({ 464, 228, 755, 650 }, indexUnitScale, anchorX, anchorY); }
        if (image == unit.hitImage) { return MakeAnchoredSpriteMetric({ 468, 283, 1000, 649 }, indexUnitScale, anchorX, anchorY); }
        if (image == unit.moveImage) { return MakeAnchoredSpriteMetric({ 484, 256, 917, 649 }, indexUnitScale, anchorX, anchorY); }
        if (image == unit.penetrateImage) { return MakeAnchoredSpriteMetric({ 105, 274, 786, 648 }, indexUnitScale, anchorX, anchorY); }
        if (image == unit.slashImage) { return MakeAnchoredSpriteMetric({ 267, 240, 755, 792 }, indexUnitScale, anchorX, anchorY); }
        return unit.standingSprite;
    }

    if (unit.character.name == L"롤랑")
    {
        if (image == unit.penetrateImage)
        {
            return MakeMotionSpriteMetric(unit.standingSprite, { 364, 424, 625, 598 });
        }
        if (image == unit.slashImage)
        {
            return MakeMotionSpriteMetric(unit.standingSprite, { 487, 419, 625, 660 });
        }
        if (image == unit.hitImage)
        {
            return MakeMotionSpriteMetric(unit.standingSprite, { 506, 424, 730, 598 });
        }
        if (image == unit.moveImage)
        {
            return MakeMotionSpriteMetric(unit.standingSprite, { 493, 407, 701, 598 });
        }
        if (image == unit.evadeImage)
        {
            return MakeMotionSpriteMetric(unit.standingSprite, { 517, 408, 725, 599 });
        }
        if (image == unit.guardImage)
        {
            return MakeMotionSpriteMetric(unit.standingSprite, { 521, 394, 636, 598 });
        }
        if (image == unit.damagedImage)
        {
            return MakeMotionSpriteMetric(unit.standingSprite, { 452, 393, 599, 598 });
        }
        return unit.standingSprite;
    }

    bool usesPeteVisual =
        unit.character.name == L"피트" ||
        unit.character.name == L"샤오" ||
        unit.character.name == L"미리스" ||
        unit.character.name == L"샤오 E.G.O";
    if (usesPeteVisual)
    {
        if (image == unit.damagedImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 502, 418, 610, 598 }); }
        if (image == unit.evadeImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 501, 407, 605, 598 }); }
        if (image == unit.guardImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 497, 413, 624, 598 }); }
        if (image == unit.hitImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 499, 400, 667, 598 }); }
        if (image == unit.moveImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 460, 421, 589, 599 }); }
        if (image == unit.penetrateImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 441, 410, 624, 598 }); }
        if (image == unit.slashImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 514, 405, 621, 598 }); }
        return unit.standingSprite;
    }

    if (unit.character.name == L"레니")
    {
        if (image == unit.damagedImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 512, 414, 604, 598 }); }
        if (image == unit.evadeImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 473, 418, 621, 598 }); }
        if (image == unit.guardImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 515, 419, 609, 598 }); }
        if (image == unit.hitImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 507, 422, 663, 598 }); }
        if (image == unit.moveImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 492, 431, 615, 598 }); }
        if (image == unit.penetrateImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 436, 422, 612, 598 }); }
        if (image == unit.slashImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 509, 421, 612, 601 }); }
        return unit.standingSprite;
    }

    if (unit.character.name == L"망치")
    {
        if (image == unit.damagedImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 449, 415, 608, 598 }); }
        if (image == unit.evadeImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 478, 416, 615, 598 }); }
        if (image == unit.guardImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 481, 435, 605, 598 }); }
        if (image == unit.hitImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 517, 418, 700, 598 }); }
        if (image == unit.moveImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 478, 434, 604, 617 }); }
        if (image == unit.penetrateImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 432, 424, 635, 598 }); }
        if (image == unit.slashImage) { return MakeMotionSpriteMetric(unit.standingSprite, { 518, 427, 618, 630 }); }
        return unit.standingSprite;
    }

    return unit.standingSprite;
}

RECT BattleScene::GetSpriteDrawRect(const BattleUnit& unit, CImage* image, bool includeVisualOffset) const
{
    const SpriteMetric sprite = GetMotionSpriteMetric(unit, image);
    const int width = (std::max)(1, sprite.width);
    const int height = (std::max)(1, sprite.height);
    int pivotX = sprite.pivotX;
    int pivotY = sprite.pivotY;

    Vec2 tunedAnchor{};
    if (TryGetMotionAnchorOffset(unit, tunedAnchor))
    {
        pivotX = tunedAnchor.x;
        pivotY = tunedAnchor.y;
    }
    else if (unit.flipHorizontal)
    {
        pivotX = width - pivotX;
    }

    const int offsetX = includeVisualOffset ? unit.spriteAnchorOffset.x : 0;
    const int offsetY = includeVisualOffset ? unit.spriteAnchorOffset.y : 0;
    const int worldX = unit.worldX + offsetX;
    const int worldY = unit.worldY + offsetY;
    return
    {
        worldX - pivotX,
        worldY - pivotY,
        worldX - pivotX + width,
        worldY - pivotY + height
    };
}

SpriteRenderMeta BattleScene::GetSpriteRenderMeta(const BattleUnit& unit, CImage* image) const
{
    SpriteRenderMeta meta;
    if (image == nullptr || image->IsNull())
    {
        return meta;
    }

    const SpriteMetric metric = GetMotionSpriteMetric(unit, image);
    meta.sourceRect = metric.sourceRect;
    if (meta.sourceRect.right <= meta.sourceRect.left ||
        meta.sourceRect.bottom <= meta.sourceRect.top)
    {
        meta.sourceRect = { 0, 0, image->GetWidth(), image->GetHeight() };
    }

    const int sourceWidth = meta.sourceRect.right - meta.sourceRect.left;
    const int sourceHeight = meta.sourceRect.bottom - meta.sourceRect.top;
    meta.scale = sourceWidth > 0 && metric.width > 0
        ? metric.width / (float)sourceWidth
        : 1.0f;

    RECT automaticBounds = resourceManager->GetOpaqueBounds(image);
    automaticBounds.left = (std::max)(automaticBounds.left, meta.sourceRect.left);
    automaticBounds.top = (std::max)(automaticBounds.top, meta.sourceRect.top);
    automaticBounds.right = (std::min)(automaticBounds.right, meta.sourceRect.right);
    automaticBounds.bottom = (std::min)(automaticBounds.bottom, meta.sourceRect.bottom);
    if (automaticBounds.right <= automaticBounds.left ||
        automaticBounds.bottom <= automaticBounds.top)
    {
        automaticBounds = meta.sourceRect;
    }
    meta.visibleBounds = automaticBounds;

    // Automatic alpha bounds provide the default foot anchor. Existing tuned
    // pivots and motion overrides remain the manual override layer.
    meta.anchorX = (automaticBounds.left + automaticBounds.right) / 2;
    meta.anchorY = automaticBounds.bottom;
    if (metric.pivotX != 0 || metric.pivotY != 0)
    {
        meta.anchorX = meta.sourceRect.left +
            (int)std::lround(metric.pivotX / meta.scale);
        meta.anchorY = meta.sourceRect.top +
            (int)std::lround(metric.pivotY / meta.scale);
    }

    Vec2 tunedAnchor{};
    if (TryGetMotionAnchorOffset(unit, tunedAnchor))
    {
        const int normalAnchorX = unit.flipHorizontal
            ? metric.width - tunedAnchor.x
            : tunedAnchor.x;
        meta.anchorX = meta.sourceRect.left +
            (int)std::lround(normalAnchorX / meta.scale);
        meta.anchorY = meta.sourceRect.top +
            (int)std::lround(tunedAnchor.y / meta.scale);
    }

    meta.offsetX = unit.spriteAnchorOffset.x;
    meta.offsetY = unit.spriteAnchorOffset.y;
    meta.diceOffsetX = unit.speedDiceOffset.x;
    meta.diceOffsetY = unit.speedDiceOffset.y - 40;
    return meta;
}

RECT BattleScene::GetBodyRect(const BattleUnit& unit) const
{
    int worldX = unit.worldX + unit.bodyMetric.offsetX;
    int worldY = unit.worldY + unit.bodyMetric.offsetY;
    return
    {
        worldX - unit.bodyMetric.width / 2,
        worldY - unit.bodyMetric.height,
        worldX + unit.bodyMetric.width / 2,
        worldY
    };
}

Vec2 BattleScene::ClampUnitPositionToBattleBounds(
    const BattleUnit& unit,
    Vec2 position,
    CImage* image) const
{
    constexpr int horizontalMargin = 72;
    RECT spriteRect = GetSpriteDrawRect(unit, image);
    int deltaX = position.x - unit.position.x;
    int projectedLeft = spriteRect.left + deltaX;
    int projectedRight = spriteRect.right + deltaX;
    int safeLeft = backgroundRect.left + horizontalMargin;
    int safeRight = backgroundRect.right - horizontalMargin;

    if (projectedRight - projectedLeft > safeRight - safeLeft)
    {
        position.x += (safeLeft + safeRight - projectedLeft - projectedRight) / 2;
        return position;
    }
    if (projectedLeft < safeLeft)
    {
        position.x += safeLeft - projectedLeft;
    }
    else if (projectedRight > safeRight)
    {
        position.x -= projectedRight - safeRight;
    }
    return position;
}

void BattleScene::DrawDamagePopup(HDC hdc, const BattleUnit& unit, int damage)
{
    if (damage <= 0)
    {
        return;
    }

    CImage* image = GetMotionImage(unit);
    RECT spriteRect = GetSpriteDrawRect(unit, image);
    int centerX = (spriteRect.left + spriteRect.right) / 2;
    RECT textRect = { centerX - 90, spriteRect.top - 82, centerX + 90, spriteRect.top - 18 };
    if (textRect.left < backgroundRect.left + 18)
    {
        OffsetRect(&textRect, backgroundRect.left + 18 - textRect.left, 0);
    }
    if (textRect.right > backgroundRect.right - 18)
    {
        OffsetRect(&textRect, backgroundRect.right - 18 - textRect.right, 0);
    }
    if (textRect.top < backgroundRect.top + 92)
    {
        OffsetRect(&textRect, 0, backgroundRect.top + 92 - textRect.top);
    }
    std::wstring damageText = std::to_wstring(damage);

    HFONT damageFont = CreateFontW(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Arita Buri KR");
    HFONT oldFont = (HFONT)SelectObject(hdc, damageFont);
    SetBkMode(hdc, TRANSPARENT);

    SetTextColor(hdc, RGB(20, 8, 8));
    const POINT outlineOffsets[] = { {-2, 0}, {2, 0}, {0, -2}, {0, 2} };
    for (const POINT& offset : outlineOffsets)
    {
        RECT outlineRect = textRect;
        OffsetRect(&outlineRect, offset.x, offset.y);
        DrawText(hdc, damageText.c_str(), -1, &outlineRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    SetTextColor(hdc, RGB(255, 40, 35));
    DrawText(hdc, damageText.c_str(), -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    if (!lastResistanceText.empty())
    {
        HFONT resistanceFont = CreateFontW(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Arita Buri KR");
        SelectObject(hdc, resistanceFont);
        RECT resistanceRect =
        {
            textRect.left,
            textRect.bottom - 9,
            textRect.right,
            textRect.bottom + 26
        };
        SetTextColor(hdc, RGB(255, 228, 150));
        DrawText(hdc, lastResistanceText.c_str(), -1, &resistanceRect,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, damageFont);
        DeleteObject(resistanceFont);
    }

    SelectObject(hdc, oldFont);
    DeleteObject(damageFont);
    SetTextColor(hdc, RGB(0, 0, 0));
}

void BattleScene::DrawStaggerPopup(HDC hdc)
{
    if (!staggerPopupVisible || staggerPopupTimer <= 0.0f)
    {
        return;
    }

    float alphaRatio = staggerPopupTimer / 1.05f;
    if (alphaRatio < 0.0f) { alphaRatio = 0.0f; }
    if (alphaRatio > 1.0f) { alphaRatio = 1.0f; }
    int alphaColor = (int)(120 + 135 * alphaRatio);
    int yOffset = (int)((1.0f - alphaRatio) * 28.0f);
    RECT textRect =
    {
        staggerPopupPosition.x - 150,
        staggerPopupPosition.y - 42 - yOffset,
        staggerPopupPosition.x + 150,
        staggerPopupPosition.y + 26 - yOffset
    };

    HFONT font = CreateFontW(42, 0, 0, 0, FW_HEAVY, FALSE, FALSE, FALSE,
        HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Arita Buri KR");
    HFONT oldFont = (HFONT)SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);

    const wchar_t* text = L"흐트러짐!";
    SetTextColor(hdc, RGB(36, 24, 0));
    const POINT outlineOffsets[] = { {-3, 0}, {3, 0}, {0, -3}, {0, 3}, {-2, -2}, {2, 2} };
    for (const POINT& offset : outlineOffsets)
    {
        RECT outlineRect = textRect;
        OffsetRect(&outlineRect, offset.x, offset.y);
        DrawText(hdc, text, -1, &outlineRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    SetTextColor(hdc, RGB(255, alphaColor, 20));
    DrawText(hdc, text, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldFont);
    DeleteObject(font);
    SetTextColor(hdc, RGB(0, 0, 0));
}

void BattleScene::DrawImpactLines(HDC hdc, const BattleUnit& actor, const BattleUnit& target)
{
    if (lastDamage <= 0)
    {
        return;
    }

    HPEN slashPen = CreatePen(PS_SOLID, 8, RGB(240, 240, 240));
    HPEN oldPen = (HPEN)SelectObject(hdc, slashPen);
    int dir = actor.position.x < target.position.x ? 1 : -1;
    MoveToEx(hdc, target.position.x - dir * 120, target.position.y - 140, nullptr);
    LineTo(hdc, target.position.x + dir * 90, target.position.y - 70);
    MoveToEx(hdc, target.position.x - dir * 80, target.position.y - 90, nullptr);
    LineTo(hdc, target.position.x + dir * 110, target.position.y - 30);
    SelectObject(hdc, oldPen);
    DeleteObject(slashPen);
}

