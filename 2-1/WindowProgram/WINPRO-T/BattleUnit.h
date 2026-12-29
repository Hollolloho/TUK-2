#pragma once

#include "CharacterData.h"
#include "BattlePage.h"
#include <set>

enum class StatusEffectType
{
    Strength,
    Feeble,
    Endurance,
    Protection,
    Vulnerable,
    Bleed,
    Burn
};

struct StatusEffect
{
    StatusEffectType type = StatusEffectType::Strength;
    int stack = 0;
    int duration = 0;
};

struct SpeedDiceSlot
{
    int speedValue = 0;
    int battlePageId = -1;
    int handPageIndex = -1;
    BattlePage equippedPage;
    int targetUnitIndex = -1;
    int targetDiceIndex = -1;
    bool hasPage = false;
    bool hasTarget = false;
    bool isEnemyIntent = false;
    bool resolved = false;

    void ClearAssignment();
};

struct SpriteMetric
{
    RECT sourceRect{};
    int width = 0;
    int height = 0;
    int pivotX = 0;
    int pivotY = 0;
};

struct SpriteRenderMeta
{
    int anchorX = 0;
    int anchorY = 0;
    float scale = 1.0f;
    int offsetX = 0;
    int offsetY = 0;
    int diceOffsetX = 0;
    int diceOffsetY = -40;
    RECT sourceRect{};
    RECT visibleBounds{};
};

struct BodyMetric
{
    int width = 96;
    int height = 132;
    int offsetX = 0;
    int offsetY = 0;
    int baseOffsetX = 0;
    int baseOffsetY = 0;
};

enum class BattleUnitMotion
{
    Standing,
    Move,
    Slash,
    Penetrate,
    Hit,
    Guard,
    Evade,
    Damaged,
    BlackSilenceS1,
    BlackSilenceS2,
    BlackSilenceS3,
    BlackSilenceS4,
    BlackSilenceS5,
    BlackSilenceS6,
    BlackSilenceS7,
    BlackSilenceS8,
    BlackSilenceS9,
    BlackSilenceS10,
    BlackSilenceS11,
    BlackSilenceS12,
    BlackSilenceS13,
    BlackSilenceS14,
    BlackSilenceS15
};

enum class BattleStagePreset
{
    Rats = 1,
    IndexProselytes = 2,
    XiaoAndMiris = 3,
    XiaoEgo = 4
};

struct BattleUnitTemplate
{
    std::wstring name = L"";
    Team team = Team::Ally;
    int slotIndex = 0;
    std::wstring imageKey = L"";
    std::wstring imagePrefix = L"";
    int corePageId = 1;
    Vec2 speedDiceOffset{};
    Vec2 spriteAnchorOffset{};
    Vec2 lightPipOffset{};
    SpriteMetric standingSprite{};
    BodyMetric bodyMetric{};
    bool flipHorizontal = false;
    int enemyProfileId = 0;
};

struct BattleUnit
{
    CharacterData character;

    int enemyId = 0;
    int baseSpeedDiceCount = 1;
    int blackSilenceUseStack = 0;
    int pendingStrength = 0;
    int pendingEndurance = 0;
    int pendingBleed = 0;
    int pendingVulnerable = 0;
    bool reverseScaleTriggeredThisScene = false;
    bool cheatInvincible = false;
    std::set<int> usedBlackSilencePageIds;
    int hp = 0;
    int maxHp = 0;
    int stagger = 0;
    int maxStagger = 0;
    int light = 0;
    int maxLight = 0;
    int emotionLevel = 0;
    int emotionCoins = 0;
    int maxEmotionLevel = 5;
    int staggeredTurns = 0;
    int speed = 0;
    int speedDice = 0;
    int equippedPageIndex = -1;
    int targetUnitIndex = -1;
    bool isAlive = true;
    bool isDeathAnimating = false;
    bool isDeathVisualRemoved = false;
    bool flipHorizontal = false;
    float deathTimer = 0.0f;
    int worldX = 0;
    int worldY = 0;
    Vec2 position{};
    Vec2 homePosition{};
    Vec2 targetPosition{};
    Vec2 speedDiceOffset{};
    Vec2 spriteAnchorOffset{};
    Vec2 lightPipOffset{};
    SpriteMetric standingSprite{};
    BodyMetric bodyMetric{};
    CImage* standingImage = nullptr;
    CImage* moveImage = nullptr;
    CImage* slashImage = nullptr;
    CImage* penetrateImage = nullptr;
    CImage* hitImage = nullptr;
    CImage* guardImage = nullptr;
    CImage* evadeImage = nullptr;
    CImage* damagedImage = nullptr;
    CImage* blackSilenceMotionImages[16]{};
    BattleUnitMotion motion = BattleUnitMotion::Standing;

    std::vector<BattlePage> hand;
    std::vector<BattlePage> drawPile;
    std::vector<BattlePage> discardPile;
    std::vector<SpeedDiceSlot> speedDiceSlots;
    std::vector<BattleDice> storedDefenceDices;
    BattlePage storedDefencePage;
    std::vector<BattleDice> storedCounterDices;
    BattlePage storedCounterPage;
    std::vector<StatusEffect> statuses;
    std::vector<StatusEffect> currentBuffs;
    std::vector<StatusEffect> nextBuffs;

    void InitFromCharacter(const CharacterData& characterData);
    void TakeDamage(int damage);
    void TakeStaggerDamage(int damage);
    void RecoverStagger(int amount);
    void RecoverLight(int amount);
    void AddMaxLight(int amount);
    void AddPageToDeck(const BattlePage& page);
    void DrawPage();
    void DrawPages(int count);
    void RecycleUsedPages();
    void AddNextBuff(StatusEffectType type, int amount, int duration = 1);
    void PromoteNextBuffs();
    void ClearCurrentBuffs();
    void SpendPageFromHand(int handIndex);
    void AddEmotionCoins(int amount);
    bool TryLevelUpEmotion();
    void UpdateDeathAnimation(float deltaTime);
    void StoreDefenceDice(const BattlePage& page, int startIndex);
    void StoreCounterDice(const BattlePage& page);
    void CancelAssignedPage(int slotIndex, bool returnToHand);
    ResistanceLevel GetHpResistance(DiceFaceType faceType) const;
    ResistanceLevel GetStaggerResistance(DiceFaceType faceType) const;
    int ApplyHpResistance(int damage, DiceFaceType faceType) const;
    int ApplyStaggerResistance(int damage, DiceFaceType faceType) const;

    bool IsDead() const;
    bool IsVisibleOnField() const;
    bool IsStaggered() const;
};
