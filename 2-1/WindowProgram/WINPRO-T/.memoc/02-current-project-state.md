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

Last synced: 2026-06-14T01:50:00+09:00

## Current Status

- `ResourceManager` caches images with `std::map<std::wstring, CImage*>`.
- `TitleScene` builds a local frame vector from individual `GetImage()` keys when animation starts.
- `TitleScene` advances `currentFrameIndex` every 0.083 seconds with delta-time accumulation.
- Lobby/Invitation/Library now use visible temporary `UIButton` hitboxes for scene transitions.
- `InvitationScene` enemy buttons use a single `selectedIndex` plus fade `state`; empty-area clicks preserve the current overlay selection.
- `StageState` is shared from `Common.h`; `InvitationScene`, `PlacementScene`, and `BattleScene` include it directly.
- `PlacementScene` loads Mouse and Command placement artwork from their stage folders.
- Normalized Gumji overlays render with full-screen source/destination `RECT {0,0,1920,1080}` so their authored panel coordinates are preserved.
- Rolland's visible right-panel bounds `{1362,7,1919,1020}` are the normalization target.
- Updated Gumji ally crops use individual full-image sources: Sedric `752x1400`, Maxim `775x1473`, and Eden `784x1456`; destinations remain unchanged.
- Current Gumji crops are Rolland `494x941`, Sedric `734x1400`, Maxim `769x1473`, and Eden `784x1456`; Rolland now correctly uses ally index 0 and the existing panel destination.
- Gumji enemy index 0 uses the `placeMent_Gumji.png` base state; the mismatched `GumjiFirst` overlay is no longer loaded or rendered.
- Mouse supports Pete/Lenny/Mangchi selection on the left panel; Command supports four enemy and four ally panel selections.
- Lenny's Mouse overlay uses its actual `536x1080` source bounds; requesting a wider source causes `CImage::Draw` to fail.
- Xiao placement uses the 1920x1080 base, a Miris left overlay, and four 1920x1080 right ally overlays.
- Xiao card hitboxes cover two left slots and five right slots; Xiao and Rolland remain the base-image defaults.
- Xiao keeps the base panel frames and replaces only content regions; exported black/gray outer frames are excluded.
- Current cropped Miris artwork is `590x1151`; its full source maps proportionally to `{0,0,523,1020}`.
- Maricha's `511x993` crop uses full source bounds and maps to the right edge `{1363,0,1919,1080}`.
- Xiao ally crops now use individual full-image source bounds: Sedric `514x987`, Maxim `512x990`, Eden `501x987`, and Maricha `511x993`; user-set destinations remain unchanged.
- Xiao allies render as three interior crops mapped to the base right selector, information, and card regions.
- Xiao right allies share source `{1372,7,1919,1080}` (`547x1073`), matching Gumji Sedric's crop size and aspect.
- The shared Xiao crop maps to Rolland's visible destination `{1362,7,1919,1020}` so every selected ally occupies the same runtime position.
- FMOD is configured through project-relative `external/fmod` paths: `inc`, `lib/<platform>`, and `bin/<platform>`.
- The after-build MSBuild target copies `fmod.dll` from `external/fmod/bin/<platform>` to `$(OutDir)`, falling back to `external/fmod/lib/<platform>`.
- `Game` owns `SoundManager`; FMOD is initialized once and updated every frame.
- Lobby, Invitation, Library, and Placement share `SoundState::Lobby` without restarting `Sound/Lobby.mp3`; Battle uses `SoundState::Battle`.
- Battle SFX can be registered and played by string key through `LoadSfx` and `PlaySfx`.
- `Game` owns `SettingOverlay`; `SceneManager` routes input to it while open and pauses the current scene update.
- `SettingScene.png` and `SoundSetting.png` are registered as `setting.scene` and `setting.sound`.
- The settings overlay supports resume, sound settings, title return, quit, back, and ESC navigation.
- Master/BGM/SFX sliders update `SoundManager` directly from mouse down/move/up events.
- `SoundManager` applies master volume through FMOD's master channel group and keeps separate BGM/SFX levels.
- Settings artwork crops 3% from each horizontal edge to fill the client width; the underlying scene is dimmed with black alpha 145.
- Debug x64 build passes with 0 warnings and 0 errors.
- Project-managed text files use CRLF; `.gitattributes` enforces `text=auto eol=crlf`.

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
