---
memoc: true
type: worklog
scope: project-memory
created: 2026-05-30T06:56:25
updated: 2026-05-30T06:56:25
status: active
tags:
  - memoc
  - memoc/worklog
---
# Fix InvitationScene select overlay render

actor: unknown
actor_source: git config user.name
branch: codex/resource-images
status: done
created: 2026-05-30T06:56:25

## Summary

- `InvitationScene` now draws the selected overlay using a separate source clip rectangle and the existing destination rectangle.
- Kept `selectOverlayRt` as the user-controlled screen position.

## Changed Files

- `.memoc/02-current-project-state.md`
- `.memoc/session-summary.md`
- `InvitationScene.cpp`
- `InvitationScene.h`

## Verification

- `MSBuild.exe Window_Programming_TermProgramming.vcxproj /p:Configuration=Debug /p:Platform=x64 /m` passed with 0 warnings and 0 errors.

## Follow-up

_None._

## Related

- [Activity](../../../activity.md)
- [Worklog](../../README.md)
- [Actor](../../../actors/unknown.md)
