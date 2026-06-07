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
# Current Project State

Last synced: 2026-06-07T00:57:00+09:00

## Current Status

- `ResourceManager` caches images with `std::map<std::wstring, CImage*>`.
- `TitleScene` builds a local frame vector from individual `GetImage()` keys when animation starts.
- `TitleScene` advances `currentFrameIndex` every 0.083 seconds with delta-time accumulation.
- Lobby/Invitation/Library now use visible temporary `UIButton` hitboxes for scene transitions.
- `InvitationScene` enemy buttons use a single `selectedIndex` plus fade `state`; empty-area clicks preserve the current overlay selection.
- `StageState` is shared from `Common.h`; `InvitationScene`, `PlacementScene`, and `BattleScene` include it directly.
- `PlacementScene` uses `selectRolland.bg` from `image/placement/selectRolland.png`, clipping the current Roland card area `{691,68,1216,1046}` for ally selection.
- FMOD is configured through project-relative `external/fmod` paths: `inc`, `lib/<platform>`, and `bin/<platform>`.
- The after-build MSBuild target copies `fmod.dll` from `external/fmod/bin/<platform>` to `$(OutDir)`, falling back to `external/fmod/lib/<platform>`.
- `Game` owns `SoundManager`; FMOD is initialized once and updated every frame.
- Lobby, Invitation, Library, and Placement share `SoundState::Lobby` without restarting `Sound/Lobby.mp3`; Battle uses `SoundState::Battle`.
- Battle SFX can be registered and played by string key through `LoadSfx` and `PlaySfx`.
- Debug x64 build passes with 0 warnings and 0 errors.

## Project Snapshot

<!-- memoc:snapshot:start -->
- Last synced: 2026-05-24T13:29:45
- Detected stack: Not detected

### Source Directories

- `.claude`
- `.vs`
- `Debug`
- `image`
- `Window_P.044c2350`
- `x64`
<!-- memoc:snapshot:end -->

## Open Tasks

- Add `titleSetting1.bg` etc. frame loads when setting animation assets exist.
- Add Battle BGM/SFX assets and register them through `SoundManager`.

## Completed Tasks

See `.memoc/worklog/` for full shared activity history.

## Commands

- `MSBuild.exe Window_Programming_TermProgramming.vcxproj /p:Configuration=Debug /p:Platform=x64 /m`

## Notes

- Invitation/Library return to Lobby via ESC or the visible upper-left temporary button.

## Change Log

See `.memoc/worklog/` and generated `.memoc/activity.md`.
