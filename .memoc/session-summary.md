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
- Unused Black Silence pages (IDs 2001-2009) show `Asset/blacksilence.png` beside card cost; icon disappears after use.
- Hovering a hand card pushes later cards 190px right; draw, hover, and click share one card rect calculation.
- Hovered card and BattleCardUI details render after the normal hand, keeping dice details above all hand cards.
- Speed passives: Xiao core pages 1101/1103 use Speed 3; ally-only Eden 2003 and Cedric 2101 use Speed 1.
- Ally slots moved to x=1180-1450/y=610-735; unit movement clamps sprite bounds to x=260-1500 and floor y=590-760.
- Home, approach, knockback, return, and Furioso pass positions use battle-bound clamping.
- Black Silence unused-page icon also renders on enlarged/detail cards using owner state and final card position.
- Crystal Atelier counter slash now uses Slash; Black Silence S5/S6 use Roland_DuelSword_Strong.
- Xiao base slash/stab/hit use Xiao_Hori/Stab/Vert; clash start plays SpeedDice_Roll.
- Whirling-Ae uses Riu_Shao_UpperAtk then Xiao_Stong_Hori.
- Aja uses S3/Charge then S4/Hit with XiaoPo on second die; Poroe plays DragonUp Start.
- Taotie uses S3+DragonUp Start, then S5+DragonUp End at damage frame.
- Non-battle left/right clicks play Ui_Click/Ui_Cancel; invitation send and reception start play Ui_Invite.
- Xiao phase 2 transition plays Ch6_Xiao_MapChange while replacing Xiao with E.G.O and switching to the Xiao map.
- Mouse cursors now load and render directly through GDI+ ARGB compositing at 64x64 with a 4px hotspot, avoiding CImage alpha corruption.
- Ally Xiao body height increased to 112px; enemy Miris reduced to 96px.
- Ally formation shifted slightly right and widened: center x=1335, left x=1185, right x=1480.
- Speed dice always render in one centered row.
- F7 toggles cheat mode (infinite light, ally HP/stagger invincibility); F8 advances Xiao phase 1 or grants victory.
- Enemy Xiao slash effects always use `Asset/횡_9.png`.
- Ally display names are fixed to 세드릭/마리차; their Miris/Xiao selections map to ally cores 2101/2102 instead of enemy cores.
- Cedric receives Speed 1, Maricha Speed 3, and both ally Miris/Xiao variants start with 4 light.
- Debug keys: F1-F3 select stages, F4 enters Xiao E.G.O phase, F5 adds Furioso to Black Silence hand, F6 starts Taotie cinematic.
- Furioso timeline increased from 4.5s to 6.82s; pass destinations alternate across the target using both units' body widths to avoid overlap.

## Open Tasks
- Add Battle BGM/SFX assets.

## Resume
- Latest UI change build skipped at user request.
