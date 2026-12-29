---
memoc: true
type: state
scope: project-memory
created: 2026-05-24T07:17:08
updated: 2026-05-24T07:17:08
status: active
tags:
  - memoc
  - memoc/state
---
# Project Rules

Durable user and project preferences live here. Update when the user gives a rule that should persist across sessions.

## Operating Rules

- Keep `AGENTS.md` and `CLAUDE.md` as short entry files; durable context belongs under `.memoc/`.
- Do not track generated output folders such as `out/`, `.next/`, `dist/`, `build/` unless the user explicitly asks.
- Update `.memoc/04-handoff.md` after substantial work so the next agent can resume quickly.
- Use `.memoc/05-done-checklist.md` before saying substantial work is complete.

## Agent Behavior Preferences

- Be factual and operational in memory docs.
- Keep logs concise; do not paste temporary command output unless it changes future work.
- Preserve user changes and avoid reverting unrelated work.
- State unverified parts honestly in the final answer and handoff.
- Do not run any git command unless the user explicitly requests it.

## Project-Specific Rules

- **대규모 리팩토링 금지**: 기존 파일 구조, 전투 흐름, 카드 선택, 타겟팅, 주사위 판정 구조 유지. 필요한 함수/필드만 최소 수정.
- **빌드 안정성 최우선**: 전체 빌드 오류 없어야 함. 오류 시 첫 번째 컴파일 에러부터 순서대로 해결.
- **파일 역할**:
  - `BattleSceneSetup.cpp`: 스테이지/유닛 생성, 샤오 페이즈 전환
  - `BattleSceneInput.cpp`: 마우스/키보드 입력, 카드/속도주사위 선택
  - `BattleSceneCombat.cpp`: 주사위 판정, 피해, 상태이상, 패시브
  - `BattleSceneAnimation.cpp`: 합 연출, 이동, 넉백, Furioso, 시네마틱
  - `BattleSceneRender.cpp`: 전투 화면/UI 렌더링
  - `BattleSceneUnits.cpp`: 유닛 관련 보조 함수
  - `BattleUnit.h/.cpp`: 유닛 상태, 손패, 덱, 빛, 흐트러짐
  - `SkillData.cpp`: 전투책장 데이터
  - `CorePageData.cpp`: 핵심책장/패시브/속도주사위 보너스
  - `ResourceManager.cpp`: 이미지 로딩, 스프라이트, alpha bounds
- **금지사항**:
  - PNG 원본 리사이즈/덮어쓰기 금지
  - 에셋 경로 변경 금지
  - enemyId 아군에게 복사 금지
  - `BattleUnit.h` 안에 `BattleScene.h` 인클루드 금지
  - 빌드 산출물 (.vs, x64, Debug, Release, obj, pdb, exe 등) 수정 금지
- **중요 구조**:
  - 다중 아군 선택 (`selectedAllyIndex` + `selectedAllySlotIndex` 기준)
  - 샤오 전투 페이즈 (1페이즈: 샤오+미리스, 2페이즈: 샤오 E.G.O)
  - Furioso는 롤랑 전용 특수 연출 (일반 공격 처리 금지)
- **우선순위**: 빌드 오류 제거 -> 다중 아군 선택/손패/속도주사위 배정 안정화 -> 캐릭터 배치와 속도주사위/빛 UI 보정 -> 샤오/미리스/샤오 E.G.O 데이터와 패시브 반영 -> Furioso, 도철, 애자, 포뢰 연출 안정화 -> 마우스 이동 시 렉 개선.
