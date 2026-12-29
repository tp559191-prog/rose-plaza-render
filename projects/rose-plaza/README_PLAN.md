# Rose by the Plaza - Concept A (storyboard + beat timings, DRAFT)
Status: NOT RENDERED. Waiting for music file from user.

## Characters (consistent every shot)
- boy: black/white hoodie-look (varsity jacket black with white strip/trim, black sleeves, white cuffs, black spiky hair, white shoes)
- girl: black/white outfit (white top, black sleeves/legs), long dark hair, white bow (small white prop bow attached as follow-VFX above hair), white shoes

## Holding-hands workaround
Engine avatars have no hands. "Holding hands" is staged as:
- boy and girl walk side-by-side very close (0.9 stud gap), shoulders angled in
- both use reachForward / rest arm poses angled toward each other
- a small linked-heart prop (two red boxes + small connector) is placed between their hands height and follows the midpoint (vfx props with follow)
- camera frames the linked-heart in mid/close shots to sell the moment

## Rose prop
Red rose = small red box (bud) + green cylinder/box (stem) as vfx props, held in front of boy (follow actor 0). When given, rose prop moves to girl's side.

## Music sync (TO BE FINALIZED WHEN MUSIC UPLOADED)
- Place uploaded music at: projects/rose-plaza/audio/music.wav (or .mp3)
- Detect beats: ffmpeg + aubio/tempo or manual markers. I will map cuts to downbeats/section changes.
- Default planning tempo: 100 BPM (0.6s/beat, 2.4s/bar). Default length: 96s (2880 frames @30fps).
- Rule: scene change on every bar/phrase boundary; major action on chorus downbeats; camera push-in every shot.

## Beat/section timing map (default 96s, 100 BPM) - RESCALE TO ACTUAL MUSIC
| Section | Time (s) | Frames | Bars | Mood / action |
|---|---:|---:|---:|---|
| Intro | 0.0-9.6 | 0-288 | 4 | Plaza establishing, soft day, boy enters alone |
| Verse 1 | 9.6-28.8 | 288-864 | 8 | Boy walks through plaza, sees girl, nervous smile |
| Pre-Chorus | 28.8-38.4 | 864-1152 | 4 | Girl turns, eye contact, both smile |
| Chorus 1 | 38.4-57.6 | 1152-1728 | 8 | Boy walks to girl, offers rose (key moment) |
| Verse 2 | 57.6-72.0 | 1728-2160 | 6 | Girl accepts rose, shy/happy reaction, close-ups |
| Chorus 2 / Bridge | 72.0-86.4 | 2160-2592 | 6 | Linked-heart hand-hold, walk together through plaza |
| Outro | 86.4-96.0 | 2592-2880 | 4 | Sunset pull-back, together, fade/hold |

## Shot list (storyboard)
S01 intro wide (0.0-4.8s, 0-144) set tabletPlaza DAY_SUN. Wide establishing, plaza empty-warm. Camera slow push in.
S02 boy enters (4.8-9.6s, 144-288) boy walks in from right (walk clip + path). Camera tracks right-to-left. Face neutralTalk->bigHappy.
S03 boy walk medium (9.6-14.4s, 288-432) boy walks toward camera-left, looking around. shrugOut beat.
S04 boy sees something (14.4-19.2s, 432-576) close-up boy, eyes look right, face nervous then bigHappy. Push in.
S05 girl reveal (19.2-24.0s, 576-720) girl standing by plaza sign, soft breeze feel (camera drift). Face happyArcs.
S06 girl turn (24.0-28.8s, 720-864) girl turns toward boy (yaw change across shots + turn pose). smile.
S07 eye contact boy (28.8-33.6s, 864-1008) over-shoulder-ish from girl side toward boy, boy smiles bigHappy.
S08 eye contact girl (33.6-38.4s, 1008-1152) reverse close-up girl, dotSmile/bigHappy, small head tilt.
S09 boy steps forward (38.4-43.2s, 1152-1296) medium, boy walks toward girl, determined/happy.
S10 rose reveal (43.2-48.0s, 1296-1440) close-up on boy holding rose prop forward (reachForward/presentPlate). Face smug->bigHappy.
S11 give rose (48.0-52.8s, 1440-1584) two-shot medium, boy offers rose, girl reacts surprised/happy. Rose moves toward girl.
S12 girl accepts (52.8-57.6s, 1584-1728) close-up girl happyArcs/bigHappy, blushy feel (warm look).
S13 together shy (57.6-62.4s, 1728-1872) two-shot, both smiling, small gap.
S14 linked-heart moment (62.4-67.2s, 1872-2016) close-up on hands area with linked-heart prop between them (workaround). 
S15 hand-hold walk starts (67.2-72.0s, 2016-2160) medium, side by side close, walk together.
S16 walk together wide (72.0-76.8s, 2160-2304) wide plaza, walking left across frame, linked heart visible.
S17 look at each other (76.8-81.6s, 2304-2448) medium tracking, they turn heads toward each other, smile.
S18 sunset turn (81.6-86.4s, 2448-2592) look shifts warmer (DUSK_MAGENTA), walking continues.
S19 final close-up together (86.4-91.2s, 2592-2736) close two-shot, both bigHappy, linked heart.
S20 outro pull-back (91.2-96.0s, 2736-2880) wide pull-back, plaza at dusk, couple small in frame together, hold.

## Notes for implementation
- Use sets: tabletPlaza (main), maybe fireStreet dusk for outro? Or keep tabletPlaza with dusk override for continuity (Concept A = plaza). Better keep plaza consistent.
- Looks: DAY_SUN for intro/verse/chorus1, PEACH_HIGHKEY or warmer DAY_SUN for verse2, DUSK_MAGENTA for outro. Smooth mood arc.
- Every shot needs camera push-in 15-25%, face changes, blinks (auto), talk false (music video) but use expressions/lips not needed.
- Add white bow as props follow girl: two small white boxes above head (offset). Test in sheet/preview.
- Add rose as props follow boy then girl.
- After music is provided: detect beats, set total frames = music duration*30, rescale cues/timings, place cuts on beats, mix music as audio bed.
