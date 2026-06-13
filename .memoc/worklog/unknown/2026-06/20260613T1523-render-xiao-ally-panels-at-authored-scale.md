---
memoc: true
type: worklog
scope: project-memory
created: 2026-06-13T15:23:38
updated: 2026-06-13T15:23:38
status: active
tags:
  - memoc
  - memoc/worklog
---
# Render Xiao ally panels at authored scale

actor: unknown
actor_source: git config user.name
branch: codex/resource-images
status: done
created: 2026-06-13T15:23:38

## Summary

- Identified the source mismatch as a roughly 500px content crop being stretched to the 558px base panel.
- Changed Xiao right allies to render cropped panel bodies 1:1 at their authored screen coordinates.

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

- Compared scaled and authored-coordinate Eden composites.
- Debug x64 MSBuild completed with 0 warnings and 0 errors.

## Follow-up

_None._

## Related

- [Activity](../../../activity.md)
- [Worklog](../../README.md)
- [Actor](../../../actors/unknown.md)
