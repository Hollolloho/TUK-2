---
memoc: true
type: worklog
scope: project-memory
created: 2026-06-13T14:05:55
updated: 2026-06-13T14:05:55
status: active
tags:
  - memoc
  - memoc/worklog
---
# Replace Xiao frames with content-only crops

actor: unknown
actor_source: git config user.name
branch: codex/resource-images
status: done
created: 2026-06-13T14:05:55

## Summary

- Replaced whole-panel Xiao overlays with content-only crops while retaining the base frames.
- Split Miris into four left regions and allies into three right regions using aspect-preserving cover placement.
- Added `Renderer::DrawImageCoverClip` to fill targets without distortion or letterboxing.

## Changed Files

- `memoc/02-current-project-state.md`
- `.memoc/session-summary.md`
- `Game.cpp`
- `Game.h`
- `PlacementScene.cpp`
- `PlacementScene.h`
- `Renderer.cpp`
- `Renderer.h`
- `ResourceManager.cpp`
- `SceneManager.cpp`
- `SceneManager.h`
- `SettingOverlay.cpp`

## Verification

- Generated and visually checked a five-panel composite simulation.
- Debug x64 MSBuild completed with 0 warnings and 0 errors.

## Follow-up

_None._

## Related

- [Activity](../../../activity.md)
- [Worklog](../../README.md)
- [Actor](../../../actors/unknown.md)
