# Session Summary Archive

Older oversized startup summaries moved by `memoc trim-summary`.

## [2026-05-24T07:17:08] archived summary (833B)

# Session Summary
Last: 2026-05-23T02:34:00
Keep each section ≤ 3 bullets. Agent-owned — updated by you, not by `memoc update`.

## Status
- TitleScene advances title animation frames every 0.083 seconds using accumulated delta time.
- Lobby buttons now move to Invitation and Library through visible temporary hitboxes.
- Debug x64 build passes with 0 warnings and 0 errors.

## Changed
- TitleScene now resets frame timing when animations start or finish.
- TitleScene::Update wraps currentFrameIndex through the loaded frame vector.
- LobbyScene creates visible temporary buttons for Invitation/Library and clears UI on finish.

## Open Tasks
- Add/load `titleSetting1.bg` etc. before `TitleState::Setting` can display actual frames.

## Resume
- Continue using `DeltaTime` accumulation for timed title animation behavior.
