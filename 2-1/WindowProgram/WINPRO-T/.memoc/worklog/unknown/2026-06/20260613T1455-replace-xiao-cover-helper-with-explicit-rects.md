---
memoc: true
type: worklog
scope: project-memory
created: 2026-06-13T14:55:27
updated: 2026-06-13T14:55:27
status: active
tags:
  - memoc
  - memoc/worklog
---
# Replace Xiao cover helper with explicit RECTs

actor: unknown
actor_source: git config user.name
branch: codex/resource-images
status: done
created: 2026-06-13T14:55:27

## Summary

- Removed `DrawImageCoverClip` and replaced runtime crop calculations with explicit source/destination RECTs.
- Extended Xiao right destinations to exclusive `x=1920` so the final edge is fully covered.

## Changed Files

- `memoc/02-current-project-state.md`
- `.memoc/session-summary.md`
- `Game.cpp`
- `Game.h`
- `PlacementScene.cpp`
- `PlacementScene.h`
- `Renderer.h`
- `ResourceManager.cpp`
- `SceneManager.cpp`
- `SceneManager.h`
- `SettingOverlay.cpp`
- `SettingOverlay.h`

## Verification

- Debug x64 MSBuild completed with 0 warnings and 0 errors.

## Follow-up

_None._

## Related

- [Activity](../../../activity.md)
- [Worklog](../../README.md)
- [Actor](../../../actors/unknown.md)
