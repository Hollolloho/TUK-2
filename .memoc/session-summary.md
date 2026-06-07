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
# Session Summary
Last: 2026-06-07T00:57:00+09:00
Replace, do not append. Keep <800B.
History: worklog. Resume risks: 04-handoff.md.

## Status
- `Game` owns and updates `SoundManager`.
- Lobby/Invitation/Library/Placement share looping `Sound/Lobby.mp3`; Battle uses a separate state.
- Named Battle SFX loading/playback APIs are ready.

## Changed
- Implemented FMOD lifecycle, BGM state transitions, and SFX registry/playback.

## Open Tasks
- Add and register Battle BGM/SFX assets.

## Resume
- Debug x64 rebuild passes; launch remains responsive.
