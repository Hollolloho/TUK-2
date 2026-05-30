// 전투장면

#pragma once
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

class BattleScene : public Scene
{
private:
    struct BattleUnitTemplate
    {
        std::wstring name = L"";
        Team team = Team::Ally;
        int slotIndex = 0;
        std::wstring imageKey = L"";
        std::wstring imagePrefix = L"";
        int corePageId = 1;
        Vec2 speedDiceOffset{};
    };

    struct BattleAction
    {
        bool actorIsAlly = true;
        int actorIndex = -1;
        int targetIndex = -1;
        int actorPageIndex = -1;
        int targetPageIndex = -1;
        bool isClash = false;
    };

    SceneManager* sceneManager;
    ResourceManager* resourceManager = nullptr;
    CImage* battleBackground = nullptr;
    CImage* cardImage = nullptr;
    CImage* diceImage = nullptr;
    RECT backgroundRect{};
    BattlePhase phase = BattlePhase::StageStart;
    std::vector<BattleUnit> allies;
    std::vector<BattleUnit> enemies;
    int turn = 0;
    std::wstring battleLog = L"Click to start battle";
    bool isTargeting = false;
    bool isTargetLocked = false;
    bool isClashAnimating = false;
    bool isReturningToHome = false;
    bool hasResolvedActionDice = false;
    bool activeActionValid = false;
    int clashAllyIndex = -1;
    int clashEnemyIndex = -1;
    int currentDiceIndex = 0;
    int lastActorRoll = 0;
    int lastTargetRoll = 0;
    int lastDamage = 0;
    DiceFaceType lastActorFaceType = DiceFaceType::Slash;
    DiceFaceType lastTargetFaceType = DiceFaceType::Slash;
    std::wstring lastActorPageName = L"";
    std::wstring lastTargetPageName = L"";
    int selectedCardIndex = -1;
    int selectedTargetEnemyIndex = -1;
    bool isEnemyIntentVisible = false;
    int visibleEnemyIntentIndex = -1;
    float clashTimer = 0.0f;
    Vec2 arrowStart{};
    Vec2 arrowEnd{};
    Vec2 enemyIntentArrowStart{};
    Vec2 enemyIntentArrowEnd{};
    RECT clashButtonRect{};
    BattleAction activeAction{};
    std::vector<BattleAction> actionQueue;

    void SetupStage();
    BattleUnit CreateUnit(const BattleUnitTemplate& unitTemplate);
    Vec2 GetSlotPosition(Team team, int slotIndex) const;
    void RollSpeedDice();
    void AssignEnemyBattlePages();
    void StartNewTurn();
    void BuildActionQueue();
    void StartNextAction();
    BattleUnit* GetActionUnit(bool isAlly, int index);
    BattlePage* GetEquippedPage(BattleUnit& unit);
    void AdvanceBattle();
    void RunClash();
    void StartClashAnimation();
    void UpdateClashAnimation(DeltaTime deltaTime);
    void DrawUnit(HDC hdc, const BattleUnit& unit, int x, int y);
    void DrawUnitSprite(HDC hdc, const BattleUnit& unit);
    bool BeginBattleCamera(HDC hdc);
    void EndBattleCamera(HDC hdc, bool cameraApplied);
    Vec2 GetBattleCameraFocus() const;
    CImage* GetMotionImage(const BattleUnit& unit) const;
    BattleUnitMotion GetAttackMotion(DiceFaceType faceType) const;
    BattleUnitMotion GetDefenceMotion(DiceFaceType faceType) const;
    void SetUnitMotion(BattleUnit& unit, BattleUnitMotion motion);
    bool IsDefenceDice(const BattleDice& dice) const;
    bool ResolveCurrentActionDice(BattleUnit& actor, BattleUnit& target);
    void DrawClashOverlay(HDC hdc);
    void DrawBattlePagePopup(HDC hdc, const BattleUnit& unit, const std::wstring& pageName, int roll, DiceFaceType faceType, bool leftSide);
    void DrawFaceIcon(HDC hdc, DiceFaceType faceType, const RECT& rect);
    CImage* GetFaceIcon(DiceFaceType faceType) const;
    void DrawDamagePopup(HDC hdc, const BattleUnit& unit, int damage);
    void DrawImpactLines(HDC hdc, const BattleUnit& actor, const BattleUnit& target);
    void DrawSpeedDice(HDC hdc, const BattleUnit& unit);
    void DrawHand(HDC hdc, const BattleUnit& unit);
    void DrawBattlePageCard(HDC hdc, const BattlePage& page, int x, int y, int index);
    void DrawClashButton(HDC hdc);
    bool IsPointInRect(int x, int y, const RECT& rect) const;
    void DrawTargetArrow(HDC hdc);
    void DrawArrow(HDC hdc, const Vec2& start, const Vec2& end, COLORREF color, COLORREF glowColor);
    bool TryShowEnemyIntent(int x, int y);
    bool TrySelectCard(int x, int y);
    bool TrySelectTargetDice(int x, int y);
    int HitTestEnemySpeedDice(int x, int y) const;
    Vec2 GetSpeedDiceCenter(const BattleUnit& unit) const;
    Vec2 GetPlayerSpeedDiceCenter() const;
    bool HasLivingUnit(const std::vector<BattleUnit>& units) const;
    BattleUnit* GetFirstLivingUnit(std::vector<BattleUnit>& units);
    BattlePage CreateBattlePage(const SkillData& skillData);
    int ApplyHpResistance(int damage, DiceFaceType faceType, const BattleUnit& target) const;
    ResistanceLevel GetHpResistance(DiceFaceType faceType, const BattleUnit& target) const;
    const wchar_t* GetPhaseText() const;

public:
    BattleScene(SceneManager* manager, ResourceManager* resource);

    void Enter(const RECT& rt) override;
    void Finish() override;
    void Update(DeltaTime deltaTime) override;
    void Render(HDC hdc) override;
    void OnMouseDown(int x, int y) override;
    void OnMouseUp(int x, int y) override;
    void OnRightMouseDown(int x, int y) override;
    void OnMouseMove(int x, int y) override;
};
