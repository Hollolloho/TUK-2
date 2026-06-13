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
Last: 2026-06-14T01:50:00+09:00
Replace, do not append. Keep <800B.
History: worklog. Resume risks: 04-handoff.md.

## Status
- Settings use `SettingScene.png` and `SoundSetting.png`.
- Main buttons resume, open sound settings, return to title, or quit.
- Sound page controls master/BGM/SFX volume and returns with button or ESC.
- Panels crop 3% horizontally to fill width; outside scene is dimmed at alpha 145.
- Lenny Mouse overlay source width matches the PNG's actual 536px width.
- Current `590x1151` Miris crop is proportionally fitted to `523x1020`.
- Maricha's `511x993` crop is fitted to the Xiao right panel.
- Xiao ally source bounds are set individually from each current crop; destinations are preserved.
- Gumji Sedric, Maxim, and Eden sources now match their current crop dimensions; destinations are preserved.
- Updated Gumji Rolland `494x941` source is assigned to ally index 0 with the existing destination.
- Gumji first enemy now uses the base placement artwork instead of the mismatched first overlay.
- Project text files are normalized to CRLF and enforced by `.gitattributes`.

## Open Tasks
- Add Battle BGM/SFX assets.

## Resume
- Debug x64 build passes with 0 warnings/errors.
