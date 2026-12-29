# Rose by the Plaza — Storyboard (Concept A)
**Status:** Draft storyboard/beat timings. **No render yet.**  
**Format:** 720x960 (portrait), 30fps, real 3D code-rendered (Remotion + Three.js, free/open-source).  
**Duration placeholder:** 96s / 2880 frames @100BPM (will be rescaled to uploaded music).

## Characters (consistent in EVERY shot)
| ID | Design (locked) | Engine mapping |
|---|---|---|
| `boy` | Black & white hoodie outfit, warm skin | spikyTop black hair (#1a1a1a); varsity torso black (#1f1f1f) + white strip/trim (hoodie look), black sleeves with white cuffs, dark pants, white shoes |
| `girl` | Black & white outfit, long dark hair, white bow, warm skin | long dark hair (#1a1418); plain white torso, black sleeves with white cuffs, black legs, white shoes; **white bow = small white prop boxes attached above head (follows girl) in every shot** |

**Consistency rules:** same `cast.json` IDs used in all shots; no other character uses black/white hero palette; girl always has white bow prop; boy always has hoodie/varsity black-white.

## Action workarounds (engine-honest, real 3D animation)
- **Walking:** `walk` clip + `path` travel (real ground movement) + camera tracking.
- **Turning:** yaw change between/within shots + body orientation toward target; head/eyes look via `look`.
- **Smiling:** face swaps (`bigHappy`, `happyArcs`, `dotSmile`) timed to beats; auto blink enabled.
- **Giving a rose:** blocky rose prop (red bud box + green stem box) follows boy's hand area (`follow`/props), then transfers to girl's side on the offer beat.
- **Holding hands (no-hand rig workaround):** boy & girl stand/walk very close (0.9-stud gap), inward yaws, `reachForward`/rest poses toward each other; a small **linked-heart prop** (two red boxes + connector, or heart-shaped block cluster) floats between their hand height and follows their midpoint. Mid/close shots frame it clearly.

## Set / look arc (connected, smooth)
- Main set: `tabletPlaza` (consistent plaza location) for continuity.
- Look arc: `DAY_SUN` (intro/verse/chorus1) -> warm `DAY_SUN` (verse2) -> `DUSK_MAGENTA` (bridge/outro) for romantic progression.
- Transitions: hard cuts on beats + whip-in/whip-out on reveals; continuous camera push-ins (15-25%) for smooth life.

## Shot list (timed to placeholder 100 BPM grid; rescale to music)

| Shot | Section | Time | Frames | Set/Look | Action (real animation) | Camera | Props/notes |
|---|---|---:|---:|---|---|---|---|
| S01 Plaza establish | Intro | 0.0-4.8 | 0-144 | tabletPlaza / DAY_SUN | Empty-feel plaza, gentle atmosphere; (boy off-frame or entering end) | Wide, slow 20% push-in, target plaza center | establish continuity |
| S02 Boy enters walking | Intro | 4.8-9.6 | 144-288 | tabletPlaza / DAY_SUN | Boy walks in from right on path (walk cycle), looks around, slight smile | Medium tracking with boy, push-in | face neutralTalk->bigHappy on entry beat |
| S03 Boy stroll | Verse 1 | 9.6-14.4 | 288-432 | tabletPlaza / DAY_SUN | Boy continues walking, relaxed shrug/wave-small beat | Medium side, push-in | walk+path continues |
| S04 Boy notices | Verse 1 | 14.4-19.2 | 432-576 | tabletPlaza / DAY_SUN | Boy slows/turns head right (look), nervous then smile | Close-up face, 15% push-in | face worried/nervous->bigHappy |
| S05 Girl reveal | Verse 1 | 19.2-24.0 | 576-720 | tabletPlaza / DAY_SUN | Girl standing near sign/wall area, gentle idle, smiles | Medium-wide reveal, whip-in then push | white bow prop visible |
| S06 Girl turns | Verse 1 | 24.0-28.8 | 720-864 | tabletPlaza / DAY_SUN | Girl turns (yaw) toward boy direction, smile grows | Medium, push-in | face happyArcs->bigHappy |
| S07 Eye contact (boy) | Pre-Chorus | 28.8-33.6 | 864-1008 | tabletPlaza / DAY_SUN | Boy faces girl, big smile, small step forward | OTS-style medium over girl shoulder line (no blocking prop) | eye-line toward girl |
| S08 Eye contact (girl) | Pre-Chorus | 33.6-38.4 | 1008-1152 | tabletPlaza / DAY_SUN | Girl smiles back, shy-happy | Close-up, push-in | face dotSmile/bigHappy |
| S09 Boy approaches | Chorus 1 | 38.4-43.2 | 1152-1296 | tabletPlaza / DAY_SUN | Boy walks toward girl (path), confident/happy | Medium tracking, push-in | rose hidden/at side |
| S10 Rose reveal | Chorus 1 | 43.2-48.0 | 1296-1440 | tabletPlaza / DAY_SUN | Close-up: boy brings rose forward (presentPlate/reachForward), smile | Close-up on upper body/rose, push-in | **rose prop appears/follows boy** |
| S11 Rose offer (two-shot) | Chorus 1 | 48.0-52.8 | 1440-1584 | tabletPlaza / DAY_SUN | Boy offers rose to girl; girl reacts surprised-delighted | Medium two-shot, push-in | rose moves toward girl on downbeat |
| S12 Girl accepts | Chorus 1 | 52.8-57.6 | 1584-1728 | tabletPlaza / DAY_SUN | Girl happy/smiling (accepts), looks at boy | Close-up girl, push-in | rose prop near girl; warm feel |
| S13 Shy together | Verse 2 | 57.6-62.4 | 1728-1872 | tabletPlaza / DAY_SUN | Both stand close, shy smiles, slight turn inward | Medium two-shot, push-in | gap narrows |
| S14 Linked-heart hold | Verse 2 | 62.4-67.2 | 1872-2016 | tabletPlaza / DAY_SUN | **Holding-hands workaround:** close poses, linked-heart prop between them | Close-up/mid framing hands area + faces readable | **linked-heart prop visible** |
| S15 Walk together starts | Verse 2 | 67.2-72.0 | 2016-2160 | tabletPlaza / DAY_SUN | They walk side-by-side (both walk+path), close gap maintained | Medium tracking, push-in | linked-heart follows midpoint |
| S16 Walk together wide | Chorus 2/Bridge | 72.0-76.8 | 2160-2304 | tabletPlaza / DAY_SUN | Couple walks across plaza together | Wide tracking, push-in | both in sync, bow/rose/heart consistent |
| S17 Look at each other | Chorus 2/Bridge | 76.8-81.6 | 2304-2448 | tabletPlaza / DAY_SUN | While walking, both turn heads toward each other and smile | Medium tracking two-shot | faces bigHappy, eye look toward partner |
| S18 Dusk shift | Chorus 2/Bridge | 81.6-86.4 | 2448-2592 | tabletPlaza / DUSK_MAGENTA | Continue walk together, romantic dusk mood | Medium-wide, push-in | look transition to DUSK_MAGENTA (smooth arc) |
| S19 Final close two-shot | Outro | 86.4-91.2 | 2592-2736 | tabletPlaza / DUSK_MAGENTA | Close together, smiling at each other/camera, linked heart | Close two-shot, gentle push-in | rose/bow/heart all present |
| S20 Pull-back hold | Outro | 91.2-96.0 | 2736-2880 | tabletPlaza / DUSK_MAGENTA | Couple together in plaza, romantic ending hold | Wide pull-back then settle, hold final frame | end hold; fade via music end (or final hold) |

## Camera/transition notes
- Default move: 15-25% push-in per shot (linear/easeOutQuad).
- Reveals (S05, S10): whip-in on first 4 frames.
- No flat side-on table staging issues (plaza is open).
- Keep faces in upper 45% of frame; caption baseline unused (music video, no captions).

## To finalize after music is uploaded
1. Save music as `projects/rose-plaza/audio/music.(mp3|wav)`.
2. Measure duration/BPM/beats; rescale frame ranges to music.
3. Snap S05/S10/S11/S14/S18/S20 to actual musical section/downbeats.
4. Build `story.json` (shot data) + render input; mix music audio.
5. User reviews storyboard/stills, then says "render" for MP4.

