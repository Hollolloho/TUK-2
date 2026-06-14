// 전투장면

#pragma once
#include "Common.h"
#include "Scene.h"
#include "BattleUnit.h"

class SceneManager;
class ResourceManager;

enum class BattlePhase {
	StageStart,
	TurnStart,
	DiceRoll,
	Select,
	Clash,
	TurnEnd,
	StageEnd,
	Victory,
	Defeat
};

enum class BattleViewState
{
    Planning,
    MovingToClash,
    ResolvingDice,
    PlayingMotion,
    ReturningHome
};

enum class ActOverlayType
{
    None,
    Start,
    Victory,
    Defeat
};

enum class BattleSoundCue
{
    BattleBgm,
    ClashStart,
    CardApply,
    CardSelect,
    CardCancel,
    CardOver,
    TurnEnd,
    RoundStart,
    DiceClick,
    DiceRoll,
    Hit,
    Guard,
    Evade,
    Death,
    Victory,
    Defeat
};

enum class BattleEffectType
{
    ClashStart,
    DiceRoll,
    Hit,
    Guard,
    Evade,
    Death,
    ReturnHome
};

enum class BattleCinematicType
{
    None,
    XiaoTaotie,
    XiaoPo
};

enum class XiaoBattlePhase
{
    None,
    Phase1_XiaoAndMiris,
    Phase2_XiaoEgo
};

struct BattleCinematic
{
    BattleCinematicType type = BattleCinematicType::None;
    bool started = false;
    bool playing = false;
    bool damageApplied = false;
    bool transitionApplied = false;
    float elapsed = 0.0f;
    float duration = 4.0f;
    int fps = 30;
    int totalFrames = 45;
};

enum class FuriosoStep
{
    Prepare,
    Revolver1,
    Revolver2,
    Penetrate,
    HitBack,
    Lance,
    Sword,
    Gauntlet1,
    Gauntlet2,
    Dagger,
    Axe,
    Mace,
    GreatSword,
    Delay,
    DualWield,
    Shotgun,
    Durandal1,
    DurandalDash,
    DurandalStrong,
    End
};

struct FuriosoCinematic
{
    bool active = false;
    bool damageApplied = false;
    float timer = 0.0f;
    FuriosoStep step = FuriosoStep::Prepare;
    bool playedStep[32]{};
    int lockedFootY = 0;
    Vec2 stepStartPosition{};
    Vec2 stepEndPosition{};
};

struct BattleEffectPreset
{
    std::wstring path;
    float duration = 0.3f;
    float scale = 1.0f;
    int offsetX = 0;
    int offsetY = 0;
    bool attachToTarget = true;
    bool flipByAttackerDirection = true;
};

class BattleScene : public Scene
{
private:
    struct SpeedDiceLayout
    {
        RECT hitRect{};
        RECT visualRect{};
        Vec2 center{};
    };

    struct BattleEffectEvent
    {
        BattleEffectType type = BattleEffectType::Hit;
        Vec2 position{};
        float elapsed = 0.0f;
        float startDelay = 0.0f;
        float duration = 0.0f;
        bool mirrored = false;
        std::wstring path;
        std::wstring imagePath;
        float scale = 1.0f;
        int frameColumns = 1;
        int frameRows = 1;
        int totalFrames = 1;
        int frameWidth = 0;
        int frameHeight = 0;
    };

    struct BattleAction
    {
        bool actorIsAlly = true;
        int actorIndex = -1;
        int targetIndex = -1;
        int actorSlotIndex = 0;
        int targetSlotIndex = 0;
        int actorPageIndex = -1;
        int targetPageIndex = -1;
        bool isClash = false;
        bool hasAppliedOnUseEffects = false;
        bool hasAppliedTargetOnUseEffects = false;
        bool targetUsesStoredDefence = false;
        bool targetUsesStoredCounter = false;
        int actorDiceCursor = 0;
        int targetDiceCursor = 0;
        BattlePageRuntime actorPageRuntime;
        BattlePageRuntime targetPageRuntime;
    };

    SceneManager* sceneManager;
    ResourceManager* resourceManager = nullptr;
    CImage* battleBackground = nullptr;
    CImage* cardImage = nullptr;
    CImage* diceImage = nullptr;
    CImage* speedDiceImage = nullptr;
    CImage* enemySpeedDiceImage = nullptr;
    CImage* allyDiceOffImage = nullptr;
    CImage* allyDiceOnImage = nullptr;
    CImage* enemyDiceOffImage = nullptr;
    CImage* enemyDiceOnImage = nullptr;
    CImage* allyBattlePageUiImage = nullptr;
    CImage* enemyBattlePageUiImage = nullptr;
    CImage* battleCardDetailImage = nullptr;
    CImage* battleCardBaseImage = nullptr;
    CImage* battleCardArtImage = nullptr;
    CImage* numberImages[10]{};
    CImage* hpBaseAllyImage = nullptr;
    CImage* hpBaseEnemyImage = nullptr;
    CImage* battleFrameImage = nullptr;
    CImage* battleFrameOnImage = nullptr;
    CImage* clashButtonImage = nullptr;
    CImage* actStartImage = nullptr;
    CImage* actVictoryImage = nullptr;
    CImage* actDefeatImage = nullptr;
    RECT backgroundRect{};
    BattlePhase phase = BattlePhase::StageStart;
    BattleViewState viewState = BattleViewState::Planning;
    std::vector<BattleUnit> allies;
    std::vector<BattleUnit> enemies;
    BattleStagePreset stagePreset = BattleStagePreset::Rats;
    int stage = 1;
    int turn = 0;
    std::wstring battleLog = L"Click to start battle";
    bool isTargeting = false;
    bool isTargetLocked = false;
    bool isClashAnimating = false;
    bool isReturningToHome = false;
    bool isClashButtonHovered = false;
    bool hasResolvedActionDice = false;
    bool hasStartedDiceMotion = false;
    bool hasArrivedForActiveAction = false;
    bool activeActionValid = false;
    bool consumeActorDice = true;
    bool consumeTargetDice = true;
    int clashAllyIndex = -1;
    int clashEnemyIndex = -1;
    int currentDiceIndex = 0;
    int lastActorRoll = 0;
    int lastTargetRoll = 0;
    int lastDamage = 0;
    bool lastDamageOnActor = false;
    bool lastHitWasHeavy = false;
    std::wstring lastResistanceText = L"";
    bool staggerPopupVisible = false;
    Vec2 staggerPopupPosition{};
    float staggerPopupTimer = 0.0f;
    float hitEffectStartTime = 0.0f;
    float hitStopRemaining = 0.0f;
    int currentBattleBgmTier = -1;
    BattleUnitMotion pendingActorMotion = BattleUnitMotion::Standing;
    BattleUnitMotion pendingTargetMotion = BattleUnitMotion::Standing;
    DiceFaceType lastActorFaceType = DiceFaceType::Slash;
    DiceFaceType lastTargetFaceType = DiceFaceType::Slash;
    std::wstring lastActorPageName = L"";
    std::wstring lastTargetPageName = L"";
    int selectedCardIndex = -1;
    int hoveredCardIndex = -1;
    int cardCacheWarmupIndex = 0;
    int selectedAllyIndex = 0;
    int selectedAllySlotIndex = 0;
    bool isAllySlotExplicitlySelected = false;
    bool isAllyHandVisible = false;
    bool isSelectedAllySpeedDiceHovered = false;
    int hoveredAllyUnitIndex = -1;
    int hoveredAllySlotIndex = -1;
    int selectedTargetEnemyIndex = -1;
    bool isEnemyIntentVisible = false;
    int visibleEnemyIntentIndex = -1;
    int visibleEnemyIntentSlotIndex = 0;
    bool isSpeedPagePopupVisible = false;
    bool isSpeedPagePopupPinned = false;
    bool visibleSpeedPageIsAlly = false;
    int visibleSpeedPageUnitIndex = -1;
    int visibleSpeedPageSlotIndex = 0;
    float clashTimer = 0.0f;
    Vec2 arrowStart{};
    Vec2 arrowEnd{};
    Vec2 enemyIntentArrowStart{};
    Vec2 enemyIntentArrowEnd{};
    RECT clashButtonRect{};
    ActOverlayType actOverlayType = ActOverlayType::None;
    float actOverlayTimer = 0.0f;
    bool isActOverlayBlocking = false;
    BattleAction activeAction{};
    std::vector<BattleAction> actionQueue;
    std::vector<BattleEffectEvent> battleEffects;
    BattleCinematic cinematic;
    FuriosoCinematic furiosoCinematic;
    XiaoBattlePhase xiaoPhase = XiaoBattlePhase::None;
    int xiaoPhaseTurn = 0;
    int lastXiaoTaotieTurn = -100;
    bool xiaoTransitioning = false;
    bool cheatModeEnabled = false;

    void SetupStage();
    void StartXiaoPhase2Transition();
    void UpdateXiaoBattleState();
    bool IsXiaoPhase1Disabled(const BattleUnit& unit) const;
    bool ShouldAutoUseXiaoTaotie(const BattleUnit& unit) const;
    BattleUnit CreateUnit(const BattleUnitTemplate& unitTemplate);
    Vec2 GetSlotPosition(Team team, int slotIndex) const;
    void RollSpeedDice();
    bool HasSpeed3Passive(const BattleUnit& unit) const;
    int GetSpeed3PassiveBonus(const BattleUnit& unit) const;
    void AssignEnemyBattlePages();
    void AutoAssignPlayerCards();
    void ClearPlayerCardAssignments();
    void ResetBattle();
    void StartNewTurn();
    void ProcessSceneEndStatuses();
    void BuildActionQueue();
    BattlePage CreateRuntimePage(const BattleUnit& unit, int handPageIndex) const;
    BattlePage BuildRuntimePageForAction(
        const BattlePage& basePage,
        const BattleUnit& owner) const;
    void StartNextAction();
    BattleUnit* GetActionUnit(bool isAlly, int index);
    BattlePage* GetEquippedPage(BattleUnit& unit, int slotIndex = 0);
    const SpeedDiceSlot* GetSpeedDiceSlot(const BattleUnit& unit, int slotIndex = 0) const;
    SpeedDiceSlot* GetSpeedDiceSlot(BattleUnit& unit, int slotIndex = 0);
    const wchar_t* GetPhaseText() const;
    void AdvanceBattle();
    void RunClash();
    void StartClashAnimation();
    void UpdateClashAnimation(DeltaTime deltaTime);
    void UpdateBattleEffects(DeltaTime deltaTime);
    void DrawBattleEffects(HDC hdc);
    void StartXiaoTaotieCinematic();
    void StartXiaoPoCinematic();
    void StartFuriosoCinematic(BattleUnit& actor, BattleUnit& target);
    bool UpdateFuriosoCinematic(DeltaTime deltaTime, BattleUnit& actor, BattleUnit& target);
    void FinishFuriosoCinematic(BattleUnit& actor, BattleUnit& target);
    void UpdateBattleCinematic(DeltaTime deltaTime);
    void DrawBattleCinematic(HDC hdc);
    bool IsActiveActionXiaoTaotie() const;
    bool IsActiveActionXiaoPo() const;
    void SpawnBattleEffect(BattleEffectType type, const BattleUnit& unit, float duration = 0.3f);
    void SpawnBattleEffect(BattleEffectType type, const Vec2& position, float duration = 0.3f);
    void SpawnBattleEffectPreset(
        const BattleUnit& attacker,
        const BattleUnit& target,
        const std::wstring& pageName,
        DiceFaceType faceType,
        int diceIndex);
    const BattleEffectPreset* FindBattleEffectPreset(
        const std::wstring& pageName,
        DiceFaceType faceType,
        int diceIndex) const;
    void QueueBattleSound(BattleSoundCue cue);
    void QueueUnitMotionSound(const BattleUnit& unit, DiceFaceType faceType);
    void UpdateBattleBgm();
    int GetBattleEmotionLevel() const;
    const wchar_t* GetBattleSoundAssetPath(BattleSoundCue cue) const;
    const wchar_t* GetUnitMotionSoundAssetPath(
        const BattleUnit& unit,
        DiceFaceType faceType) const;
    const wchar_t* GetBattleEffectAssetPath(BattleEffectType type) const;
    void DrawUnit(HDC hdc, const BattleUnit& unit, int x, int y);
    void DrawUnitBase(HDC hdc, const BattleUnit& unit);
    void DrawUnitSprite(HDC hdc, const BattleUnit& unit);
    void DrawUnitBattleHud(HDC hdc, const BattleUnit& unit);
    bool BeginBattleCamera(HDC hdc);
    void EndBattleCamera(HDC hdc, bool cameraApplied);
    Vec2 GetBattleCameraFocus() const;
    float GetBattleCameraZoom() const;
    CImage* GetMotionImage(const BattleUnit& unit) const;
    SpriteMetric GetMotionSpriteMetric(const BattleUnit& unit, CImage* image) const;
    SpriteRenderMeta GetSpriteRenderMeta(const BattleUnit& unit, CImage* image) const;
    RECT GetSpriteDrawRect(const BattleUnit& unit, CImage* image, bool includeVisualOffset = true) const;
    RECT GetBodyRect(const BattleUnit& unit) const;
    Vec2 ClampUnitPositionToBattleBounds(
        const BattleUnit& unit,
        Vec2 position,
        CImage* image) const;
    void FaceUnitToward(BattleUnit& actor, const BattleUnit& target);
    void RestoreDefaultFacing(BattleUnit& unit);
    void SetApproachTargets(BattleUnit& actor, BattleUnit& target, bool moveTargetForClash = true);
    bool ShouldMoveActorForActiveAction() const;
    bool ShouldMoveTargetForActiveAction() const;
    int GetApproachGapForCurrentDice(const BattleUnit& actor) const;
    enum class KnockbackType
    {
        None,
        Small,
        Normal,
        Large,
        AttackerMotionOnly
    };
    KnockbackType GetKnockbackTypeForCurrentDice(const BattleUnit& attacker) const;
    int GetKnockbackDistanceForCurrentDice(const BattleUnit& attacker) const;
    void ApplyHitKnockback(BattleUnit& attacker, BattleUnit& damagedUnit);
    BattleUnitMotion GetAttackMotion(DiceFaceType faceType) const;
    BattleUnitMotion GetDefenceMotion(DiceFaceType faceType) const;
    BattleUnitMotion GetPageDiceMotion(
        const BattleUnit& unit,
        const BattlePage& page,
        int diceIndex,
        DiceFaceType fallbackFaceType) const;
    void SetUnitMotion(BattleUnit& unit, BattleUnitMotion motion);
    void ApplyStaggerDamageWithPopup(BattleUnit& unit, int damage);
    bool ResolveCurrentActionDice(BattleUnit& actor, BattleUnit& target);
    const std::vector<BattlePageEffect>& GetBattlePageEffects(const BattlePage& page) const;
    int ApplyBattlePageEffects(
        const BattlePage& page,
        BattlePageEffectTrigger trigger,
        BattleUnit& user,
        BattleUnit& target);
    bool ResolveAreaAttackDice(BattleUnit& actor, BattleUnit& primaryTarget);
    void LogCombatEvent(
        const wchar_t* eventName,
        const BattleUnit* unit = nullptr,
        int slotIndex = -1,
        const BattlePage* page = nullptr,
        int actorRoll = -1,
        int targetRoll = -1,
        bool massDestroyed = false) const;
    void DrawTopBattleFrame(HDC hdc);
    void DrawActOverlay(HDC hdc);
    void DrawClashOverlay(HDC hdc);
    void DrawBattlePagePopup(HDC hdc, const BattleUnit& unit, const BattlePage& page, int diceCursor, int roll, bool leftSide);
    void DrawFaceIcon(HDC hdc, DiceFaceType faceType, const RECT& rect, bool isCounter = false);
    CImage* GetFaceIcon(DiceFaceType faceType, bool isCounter = false) const;
    void DrawDamagePopup(HDC hdc, const BattleUnit& unit, int damage);
    void DrawStaggerPopup(HDC hdc);
    void DrawImpactLines(HDC hdc, const BattleUnit& actor, const BattleUnit& target);
    void DrawSpeedDice(HDC hdc, const BattleUnit& unit);
    void DrawNumberImages(HDC hdc, int value, const RECT& rect, int maxDigitHeight);
    SpeedDiceLayout GetSpeedDiceLayout(
        const BattleUnit& unit,
        int slotIndex = 0) const;
    RECT GetSpeedDiceRect(const BattleUnit& unit, int slotIndex = 0) const;
    void DrawEnemyIntentPage(HDC hdc);
    void DrawSelectedAllyPage(HDC hdc);
    void DrawSpeedDicePagePopup(HDC hdc);
    void DrawHand(HDC hdc, const BattleUnit& unit);
    void DrawBattlePageCard(
        HDC hdc,
        const BattlePage& page,
        int x,
        int y,
        int index,
        const BattleUnit* owner = nullptr);
    void DrawHoveredCardDetails(HDC hdc, const BattleUnit& unit);
    void DrawRuntimeBattleCard(
        HDC hdc,
        const RECT& dest,
        const BattlePage& page,
        bool detailed,
        float rotationDegrees = -11.0f,
        bool cacheOnly = false,
        const BattleUnit* owner = nullptr);
    int HitTestHandCard(const BattleUnit& unit, int x, int y) const;
    RECT GetHandCardRect(const BattleUnit& unit, int cardIndex) const;
    void DrawClashButton(HDC hdc);
    void DrawBar(HDC hdc, const RECT& rect, int value, int maxValue, COLORREF fillColor, COLORREF backColor);
    bool IsPointInRect(int x, int y, const RECT& rect) const;
    void DrawTargetArrow(HDC hdc);
    void DrawSlotTargeting(HDC hdc, bool focusIsAlly, int unitIndex, int slotIndex);
    void DrawArrow(HDC hdc, const Vec2& start, const Vec2& end, COLORREF color, COLORREF glowColor, bool bothEnds = false);
    bool TryShowEnemyIntent(int x, int y);
    bool TryShowSpeedDicePagePopup(int x, int y, bool pinned);
    void HideSpeedDicePagePopup();
    bool TrySelectCard(int x, int y);
    bool TrySelectTargetDice(int x, int y);
    int HitTestEnemySpeedDice(int x, int y) const;
    int HitTestAllySpeedDiceSlot(int x, int y, int* outSlotIndex) const;
    int HitTestEnemySpeedDiceSlot(int x, int y, int* outSlotIndex) const;
    Vec2 GetSpeedDiceCenter(const BattleUnit& unit) const;
    Vec2 GetSpeedDiceCenter(const BattleUnit& unit, int slotIndex) const;
    Vec2 GetPlayerSpeedDiceCenter() const;
    bool HasLivingUnit(const std::vector<BattleUnit>& units) const;
    BattleUnit* GetFirstLivingUnit(std::vector<BattleUnit>& units);
    HFONT cachedTitleFont = nullptr;
    HFONT cachedSubtitleFont = nullptr;
    HDC cachedDimDC = nullptr;
    HBITMAP cachedDimBitmap = nullptr;
    HBITMAP cachedOldDimBitmap = nullptr;

public:
    BattleScene(
        SceneManager* manager,
        ResourceManager* resource,
        StageState selectedStage);

    void Enter(const RECT& rt) override;
    void Finish() override;
    void Update(DeltaTime deltaTime) override;
    void Render(HDC hdc) override;
    void OnMouseDown(int x, int y) override;
    void OnMouseUp(int x, int y) override;
    void OnRightMouseDown(int x, int y) override;
    void OnMouseMove(int x, int y) override;
    void OnKeyDown(WPARAM key) override;
};
