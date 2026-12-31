# Masterology (formerly Polisher) — resume here (updated 2026-10-18, v0.29.4)

Read this first in a new chat. Code: github.com/DK7602/polisher. Newest work: branch
`claude/eloquent-einstein-sscadx` (v0.29.1 = Cakewalk in the DAW list; v0.29.0 = your DAW shared by the trio;
v0.28.0 = one song style shared with Voxology / Mixology, 2026-10-15;
v0.27.0 = Auto Analyze, 2026-10-15; v0.26.0 = the suite link with Voxology /
Mixology; v0.25.0 = the rename to Masterology). Merge to `main` when ready. Download Masterology-Windows from the latest
green Actions run (v0.29.1: run 38806354435; v0.27.0: 38756168366; v0.26.0: 38657259925). The newest thread is "Masterology Auto
Edit" (started 2026-10-15).
CI: pushes build Windows only (private repo minutes; macOS counts 10x). Mac build on request:
Actions -> Build & Test -> Run workflow ("Also build macOS" ticked), or ask Claude to trigger it.

## v0.47.0 Targets measured on released songs (2026-12-28, Mixology's "Sonicology continued" thread)

The user: "I need them to Master, mix, and set vox based on pro songs not mine" -> "Yes fix the targets". Full story,
numbers and tools: Mixology's claude/RESUME-HERE.md "Pro targets research" and tools/pro (make_tables.py prints the
Masterology curves too).
- genreTargetCurve (AutoMaster.cpp): AcousticBrainz releases from 2000 on per Discogs genre, as analyseMix measures them
  (Bark bands -> 7 bands per Hz, corrected by the conversion's bias on MUSDB18 / MoisesDB songs measured both ways).
  Trap / Hip-Hop {-4.6, 0.5, -0.2, 0.8, 0.0, -1.0, -3.8} (was {-5, 2, 0.5, 0, -0.5, -2.5, -7} from Pestana 2013):
  the old curves wanted up to 2.5 dB more bass and 3-4 dB less air (hip-hop, R&B, EDM) than released masters.
- genreVocalLevelDb: measureStemLevels on songs with stems (MoisesDB 240, MUSDB18 144): trap / R&B -6.0 (was -3.0 from
  the user's 13 songs), pop -6.5, EDM -10.5, rock -7.0, acoustic -7.0. test_stemeq's rule checks moved by -3.
- test_genrecurve: the curve at a band centre within 0.6 dB of its norm (was 0.5; Acoustic's measured low mids: 0.51).
- Manual "Where the genre targets come from" + the Claude Docs copy (inserted after "What to expect"; version line).

## v0.29.6 "Choose Style" instead of "Trap / Hip-Hop" (2026-10-30, thread "Masterology Auto Edit")
- User (after installing Beta 6, which "opens bigger now"): the style pill defaulted to "Trap / Hip-Hop", which is no longer
  an option in the shared 75-style list: "it should say Choose Style or default to another style".
- UI only: with no song style chosen the pill reads "SONG STYLE / Choose Style" (index.html too); tooltip says Auto-Master
  uses its hip-hop settings (or the older project's genre) until one is picked; either arrow then picks the genre's first
  style (AM_FIRST_STYLE). The dotted line's legend / EQ Learn name: targetShort() = "Hip-Hop", or "Trap" for a trap.*
  style, for Auto-Master genre 0 (others unchanged); refreshAmChoices redraws it. ui_smoke checks all of it.
- Beta 7 suite installers: Mixology run 41044275423 (label "Beta 7", version 0.7.0 = Beta 6 + Masterology 0.29.6, 6791108),
  success. Masterology CI for 6791108: run 41044247076, green.
- Still saying "Trap / Hip-Hop": Auto-Master's own genre name in the report / undo label / toasts ("masters it as") and
  its reasons ("typical Trap / Hip-Hop masters"); offered to rename, not done.

## v0.29.5 Opens at a proper size (2026-10-30, thread "Masterology Auto Edit")
- User (screenshot in Cubase): "when masterology opens it needs to open in a bigger window, this opens too small. please
  change in the sonicology package as well as masterology solo package".
- Cause (a v0.29 bug): the editor constructor called setResizeLimits on the still 0 x 0 editor; JUCE then
  setBoundsConstrained -> 800 x 450 -> resized() remembered 800 under "uiWidth" BEFORE the constructor read the saved
  width, so it opened at the minimum every time (the saved size was overwritten too). Checked on Linux under Xvfb
  (xdotool + xwininfo on the Standalone): old build 800 x 450 on a 1920 x 1080 screen.
- Fix: read the saved width first; sizeReady flag (resized() remembers only after the constructor's setSize); new
  default kOpenWidth x kOpenHeight = 1440 x 810 (fitWidth still keeps it on smaller screens); property renamed to
  "uiOpenWidth" so projects saved with the bad 800 open at the new default. Measured: 1440 x 810 at 1920 x 1080, 1187 x 668
  at 1366 x 768. Manual's window line updated.
- The Sonicology installer builds Masterology from this branch (Mixology repo, .github/workflows/sonicology.yml,
  input masterology_ref). Beta 6 suite installers: Mixology run 40996902871 (label "Beta 6", version 0.6.0 = Beta 5's
  Mixology 0.22.0 + Voxology 0.52.1 + Masterology 0.29.5, f4ccd42), success. Masterology CI for f4ccd42: run 40996813178, green (Windows tests + pluginval 10 + VST3 validator, sanitizers, UI smoke).

## v0.27.0 Auto Analyze (2026-10-15, thread "Masterology Auto Edit")
User: "we just added an auto analyze in mixology (v0.11.0). once the auto master has been run it should also have an auto
analyze option as well. it could then give option to edit in the learn window as it picks up changes and new edit needs."
- Design (no duplicate rules: it re-runs the real polisher::autoMaster and diffs): dsp polisher/AutoAnalyze.h/.cpp
  (tests/test_autoanalyze.cpp [autoanalyze]): chainValues(chain) = every control Auto-Master sets (apply() now uses it, the
  report's "values" = it minus hidden ulSquashSet); planEdits(planned = report values, fresh, current): additive knobs move by
  fresh - planned FROM THE CURRENT VALUE (the user's offsets stay), dynX / Atk / Rel / rtRelease / release / ulLength by ratio,
  choices (modes, focus, clipOn, oversampling, adaptive) and Stem EQ suggestions go to fresh when Auto-Master changed its mind,
  bassMono 0 = off is a choice, ulSquashSet hidden (rides with a Unlimiter edit); never moved: module switches, bypass, eqFreq /
  eqMode, glue*, Impact / Sustain, Channels, maxBassFirst, stemOn / stemKeep. A module is offered when one control moves by its
  worth (EQ / Drive / Trim / dynGain 0.75 dB, dynThr 1.5, ratio 0.3, satDrive 1.5, clipLevel 0.5, ceiling 0.25, img 5 %, other
  % 10, ratio kinds 25 %, bassMono 20 %); smaller moves ride along (shown = false). sameAdvice() = same modules + targets within
  half the worth. overlapSeconds(). Measured: a mix 3 dB louder -> Drive (or Trim) -2..-4 dB, dyn thresholds +3; Presence +4
  -> eqGain6 down >= 0.7; the same clip twice -> no edits (deterministic).
- SongStats::hookSpans (SongListener::stats): every 100 ms hop inside a 12 s window within kHookWithinLu = 1 LU of the loudest
  window, joined into timeline spans (split at jumps / > 0.5 s gaps); empty without positions. Saved in the report's
  listen.hookSpans. A window reaching ~2 s into the verse next to a chorus counts (by design).
- AutoMasterController (plugin): Auto Analyze reuses THE SAME SongListener (no extra memory) via watchFlag (capture() feeds
  when listening OR watching); start() stops watching and cancels a check first. autoTick() at 5 Hz (updateTimer(): 15 Hz
  while Auto-Master runs, 5 Hz while Auto Analyze is on or a check runs). Pauses ("aaPause"): off / noReport / busy /
  settings (amGenre, amIntensity, amTarget or the reference name differ from the report's new "settings" object; edits hidden and APPLY refused while settings / noReport / busy) / closed
  (editor sets setEditorOpen) / stopped / listening / hook / checking / cantJudge / "" (checked). Window restarts: 4 s
  without music (kWatchStopMs, as Auto-Master's song end), Mixology hand-off key change (processor hashes flags + 4 tone values + style in
  updateSuite -> setMixKey), 90 s of music, a new report time (new Auto-Master run: advice cleared, aaSession++). Check: >= 20 s
  heard, the loudest 12 s judged once (again only when another part became loudest, >= 15 s later), gate = overlap with
  hookSpans >= 6 s (no hook data or no positions: allowed; old reports fall back to loudStart/loudEnd), then autoMaster on
  the clip with currentSettings() + the stored tone on the pool (one thread, shared with Auto-Master). takeFresh: fresh =
  chainValues + stem suggestion (or current stems); info: loudDb (capturedLufs vs report capturedLufs), bandDb (vs report
  mixStats, now always saved), new notes (titles not in the old report), fresh reasons. recomputeEdits every tick (knobs
  moved -> "now -> new" follows), clamps / snaps to each parameter's range, bumps aaVersion on change. applyAutoEdit /
  keepAutoEdit(module | "all"): one undo group "Auto Analyze: Maximizer" / "Auto Analyze: keep X as it is" / "every edit";
  writes fresh values into the report's "aaPlan" (planned = values overlaid by aaPlan, rounded to 1e-4; "values" /
  "reasons" stay Auto-Master's own for Learn's module pages); undo restores both. Stem apply also sets stemOn; apply or
  keep on stem drops the report's stemSuggest. Stem ids are in fresh only when the check made a suggestion (the user's
  own Stem moves are never offered back); stem planned = the report's stemSuggest else the current knobs.
- Review fixes (fresh-eyes agent): ratio worth judged as |log(f/plan)| (80->100 = 100->80), additive worth epsilon 1e-4;
  Mono Below: a choice only when Auto-Master's on/off changed, a user's Off stays off; changeReport catches up with a
  report changed by undo first; a failed check leaves "checking"; Mixology key keeps its last value when a read fails
  and hashes only analysed + tone + style; overlapSeconds merges repeated spans; aaOn atomic.
- Processor: setAutoAnalyze (marks the project changed); XML attribute autoAnalyze="1" (absent = off); a restore off the
  message thread is applied by the processor timer (pendingAutoAnalyze). Editor: frame aaOn / aaPause / aaHeard / aaEdits /
  aaVersion; native setAutoAnalyze, getAutoAnalyze (JSON: on, pause, heard, checked, updated, hasCheck, mix {loudDb, lufs,
  bandDb, notes, reasons}, edits [{module, title, changes [{id, name, from, to, fromText, toText}]}]), applyAutoEdit,
  keepAutoEdit.
- UI: Learn strip at the top of module pages and the report (AUTO ANALYZE toggle with a lamp + "N NEW EDITS · SEE" / "WHAT IT
  HEARS" / "HOW IT WORKS"), learnView "auto" = renderAutoLearn (status line, mix change text, one card per module with
  APPLY / KEEP MINE, APPLY ALL / KEEP ALL MINE, new notes, HOW IT WORKS). Auto-Master button sub-line says "Auto Analyze: N new
  edits in Learn". Toast when new edits arrive. mock: window.__mockAa, __polisherMock.aaCheck(). ui_smoke checks it.
- Tests: engine [autoanalyze] 7 cases; plug-in [autoanalyze] 2 (whole flow with a playhead: hook gate, unchanged mix = no
  edits, chorus +3 dB -> Drive edit, apply = 1 undo step, undo brings it back, keep, user offset kept, settings pause, state
  round trip, Auto-Master start = busy; and no allocation on the audio thread while watching). Local builds: see v0.23 notes
  (JUCE 8.0.15 in the scratchpad); Playwright: npm i playwright@1.56.1 in the scratchpad, symlink node_modules into the repo
  (ESM ignores NODE_PATH), copy JUCE's native/javascript/*.js to plugin/ui/juce/, serve plugin/ui on :8765. Remove the symlink
  before committing.
- v0.27.0 CI green: run 38756168366 (66d62b9, Windows: build, engine + plug-in tests, pluginval 10 + VST3 validator; UI smoke).
- NOT YET HEARD / USED by the user. Ask them: run Auto-Master, switch Auto Analyze on, change the mix in Mixology (e.g. 808 +3
  dB), play through the hook, and see whether the cards make sense.

## v0.29.4: the full audit (2026-10-18, from Mixology's "Mixology audit" thread)
- Five parallel reviews (audio, Auto-Master engine, UI, shell / threads, suite + docs + CI; reports were in the session
  scratchpad), then four fix helpers on branches audit-audio / audit-engine / audit-ui / audit-shell, merged here.
  Released with Mixology 0.21.1 and Voxology 0.52.1 (shared SuiteLink.h: Presence + DAW detection; layout stays 4).
- Audio: a NaN / inf sample no longer silences the master for good (input sanitised, chain reset + silent block if the
  output goes bad, every module's memory guarded incl. Stem EQ's GRU and Bass First's split; tests/test_nonfinite.cpp);
  Drive / Input Trim / MATCH glide 20 ms at any buffer (polisher::GainGlide); MATCH switches sides after the clipper +
  limiter delay (no snap / hole; at Drive +10 an A->B swell of ~2.3 dB / 15 ms remains); per-chunk host time; the
  correlation meter on the final master; reset() clears look-ahead on stop / locate; NaN in a saved state -> default.
- Auto-Master / Auto Analyze: the hook gate (11 of 12 s inside the hook spans, 0.5 LU, loudest part settled) - no
  more bogus Drive edits on an unchanged song; a robust recurring-peak reading (Clip Level worth 1 dB); KEEP MINE holds
  (aaKeep); Stem EQ suggestion from 0 dB when Stem EQ is off; masters to the song's style (MixHandoff.h has the 75
  styles with mixstyles.js's bass / scoop / air, a test keeps them equal; style curve offset <= 1-2 dB, soft / hard
  styles' clipping and saturation; fixed mappings: Epic Trailer -> EDM, Country Modern / Pop and Worship Modern -> Pop,
  Outlaw / Southern -> Rock, Ambient -> Pop); Stream -14 aims the whole song at -14 after a full listen (>= 60 s, ended
  by itself, +2.5 LU max); a failed try keeps the last report; a state load stops a run; report texts.
- UI (look unchanged, pixel-compared): Learn built off-screen (no lost clicks), wheel / Shift / trackpad / skewed
  ranges, odd frame fields, older macOS (inset longhands, flex-gap fallback, JUCE index.js private method renamed in
  getResource: macOS 11 works), WebView2 browser keys / menu blocked, type-in, knob focus, EQ point grab offset, stale
  echoes, keyboard / aria, version injected (withInitialisationData), realtimeExport daws.js phrase, window size /
  module / LEARN remembered (state properties uiWidth / uiModule / uiLearn), right-click = host parameter menu.
- Shell: hidden stateRev parameter so Logic (AU) marks the project changed; suite::Presence (join at prepareToPlay,
  leave at releaseResources: inactive projects don't share style / DAW or look present); Found DAW sticks; Studio Pro /
  ILBridge / AUHostingService detection (suite::dawFromHost); pollReference from the processor timer; window min
  800x450 and fits the screen; gestures; reference loader (sample-rate check, shared thread, cloud-only files
  refused); macOS Standalone mic permission; BASIC VIEW if WebView2 never starts (15 s); FROM MIXOLOGY placement check
  (plugin/HandoffCheck.h: Mixology's short-term vs Masterology's input); mono only when Masterology hears mono; a
  preset follows the project's style; bypassed > 8 s releases the master slot.
- CI / docs: Mac tests tolerate float rounding (Mac builds never finished before), the download packs the manual +
  docs/INSTALL.txt (Mac .tar.gz keeps permissions), sanitizers every push, auval needs its success line, NEEDS_WEB_BROWSER
  (Linux); manual: installer / every DAW / one headroom rule (peaks -6 to -3 dBTP) / suite troubleshooting; live copy
  link moved from the manual to the README.
- v0.29.4 CI green: run 39098724843 (6896b04; the sanitizer job now takes ~80 min with the new Auto Analyze tests).
  In the Beta 4 suite installers (Mixology run 39098727832).
- Not done (ideas): layout 5 (Masterology tells Mixology "fix it in the mix"), 8x true peak, linear-phase option,
  noise-shaped dither, Stem EQ model skipped when unused, ControlParameterIndexUpdater.

## v0.29.3: suite link 4 (2026-10-17, from Mixology's "Mixology audit" thread)
- Released with Mixology 0.21.0 and Voxology 0.52.0: SuiteLink.h / .cpp layout 4 (Mixology's answer to each Voxology,
  the beat key for Honey Tune, the release fence in lockStyle; the same files in all three, Mixology is the master
  copy) and test_suite.cpp synced. Older suite plug-ins don't see 0.29.3.
- Masterology now publishes MasterInfo.inputPeakDbtp (input true peak; it was always -100). Manual: the version line
  and the minimum versions (live Claude Docs copy updated too).
- Masterology's own full audit is next (user: "after Mixology we'll do the same with Voxology and Masterology").

## v0.29.1: Cakewalk (BandLab) in the DAW list (2026-10-15, from Mixology's thread)
- v0.29.0 = your DAW shared by the trio (Settings > DAW, daws.js, {daw:...} tokens in AutoMaster.cpp, suite link
  layout 3). v0.29.1 adds "cakewalk" (Cakewalk by BandLab, Sonar): BandLab's web studio can't host plug-ins.
- CI green: v0.29.1 run 38806354435 (6c75144), v0.29.0 run 38802562687 (bb1a64c). Live manual doc updated to 0.29.1.

## v0.28.0: one song style for the trio (2026-10-15, done from the "Mixology part 2" thread, on top of v0.27.0)
- User (in the Mixology thread): one style list for all three, Mixology's (14 genres, 75 styles), a pop-up picker in
  each, and when two or three are in a project a style change in one changes all. "yes go ahead, do it here".
  Also a suite rule: Auto Analyze stays on across sessions (v0.27.0 already saves the switch with the project).
  The style feeds Auto Analyze's mix key through Mixology's hand-off (styleKey), so a style change restarts its listen.
- suite/SuiteLink.h + .cpp (master copy in DK7602/mixology): kLayout 2 (older builds don't see newer ones: update all
  three together). StyleSlot (seqlock taken by CAS: several writers) + StyleInfo {key, name, pickedAt (wallMs), from}
  + SongStyle helper: pick(), sync() a few times a second (true = another plug-in's newer pick replaced ours),
  save()/restore() "key|name|pickedAt|from", leave() on close (the slot lapses at once when its last holder goes,
  else after kAliveMs). The newest pick wins, also after reopening (pickedAt is saved). tests/test_suite.cpp has the
  same new case as Mixology's (same file in Voxology too).
- plugin/ui/mixstyles.js: Mixology's list, THE SAME FILE IN ALL THREE (keys never change).
- Processor: songStyle (styleLock), pickStyle(key, name) (from the window), updateSuite() syncs; a change sets
  amGenre = handoff::genreForMixStyle(key) (only Auto-Master's next run and the dotted line use it); publishMaster's
  genreName = the style's name when one is chosen; state attribute "songStyle" (absent until one is chosen: an old
  project follows Mixology's). Editor: native pickStyle, frame.songStyle {key, name, from, version}.
- UI: genre pill shows the style (genre small above, style below), click = picker (genres left, styles right, the
  manual's look); arrows step the styles of the song's genre (from AM_FIRST_STYLE[amGenre] when none chosen); toast
  when another plug-in picked it. mock.js simulates pickStyle. Plug-in test "[plugin][suite]" (the song's style ...).
- Manual updated (Your first master step 1, With Voxology and Mixology) and its live Claude Docs copy.

## NAME CHANGE: Polisher -> Masterology (v0.25.0, 2026-10-13)
User renamed the plug-in Masterology and supplied the logo (chrome crown + red/blue waves + MASTEROLOGY). Older
notes below still say "Polisher": same product. Renamed: PRODUCT_NAME "Masterology" (Masterology.vst3 /
.component), COMPANY_NAME "Masterology Audio", every user-facing string (UI, manual, Blind Test now
MasterologyBlindTest, CI artifact Masterology-Windows / -macOS), README, LICENSE, comments. Kept on purpose (so
saved projects / presets still load and nothing internal churns): repo name, CMake target `Polisher` (so the
build folder is still build/plugin/Polisher_artefacts), project(Polisher), the POLISHER_* CMake options, the
`polisher` namespace / include dir / polisher_dsp / polisher_tests, the class names (PolisherAudioProcessor,
PolisherWebEditor, PolisherUI), the plug-in codes Plsh / Pls1, BUNDLE_ID com.polisheraudio.polisher, the
"polisherMeters" event, localStorage keys polisher.*, and docs/manual/polisher-manual.md. Blind Test matches the
reference master by "masterology" OR "polisher" in the file name. Manual Install: delete the old Polisher.vst3
first (same class ID, so Cubase would see two copies).
Header: one image plugin/ui/assets/logo.webp (cut from the user's transparent PNG, 840x265) replaced
wave.png + title_band.webp. .logo 262x83, margin -3px -8px 0 -1px: placed to match the user's mock-up exactly
(the name sits just above the header's bottom edge; user: "too high off the bottom frame" when it was higher).
Click it still toggles the mono theme. ui_smoke lets the logo hang up to 16 px past the row's left edge.
The live manual copy (Claude Docs doc 3bf99dd7..., now titled "Masterology User Manual") is renamed to match
(v0.25.0, install step about Polisher.vst3, Blind Test names, diagram caption); it was already in step with v0.24.

## UPGRADE PLAN (user 2026-10-12, this branch is the current one: "all new builds should be in that")
Gap list vs Ozone 12 Advanced, Claude's order (user: "do 1-8 and the items already on list in the order you
think is best"). Already on this branch before the list: Listen/Solo (5 modules), snapshots + undo, Match ref,
genre target line. Remaining, in order:
1. Punch per band = Dynamics IMPACT - DONE v0.17.0 (below).
2. 808 focus -> built as Dynamics SUSTAIN (user: "no need to be redundant"; Ozone-style Low End Focus would
   duplicate Bass Control Punch / Sub Tame + LOW Impact) - DONE v0.18.0 (below).
3. Pro EQ -> built as Stereo / Mid / Side per Tonal EQ band - DONE v0.19.0. Skipped as redundant (user rule
   "no need to be redundant"): dynamic EQ bands (Resonance Tamer Harshness/Boxiness + Dynamics bands do it);
   linear phase (adds latency + pre-ringing, little gain for broad master moves) - offer only if asked.
4. Maximizer -> Bass First (808-aware / multiband limiting) + Dither - DONE v0.20.0. Skipped: transient-aware
   mode (Soft Clipper + Impact cover it); codec preview (needs an MP3/AAC encoder in the plug-in; -1 dBTP
   ceiling covers the clipping risk) - offer only if asked.
5. Multiband saturation -> Saturation Focus Highs only + Bass + Highs - DONE v0.21.0 (Bass only already existed;
   no per-band Drive/Mode: one Drive, the bands bend at their own offsets - offer per-band amounts only if asked).
6. Mid/side on more modules -> Dynamics Channels + Saturation Channels - DONE v0.22.0 (below). Skipped as
   redundant: Imager is already M/S, Tonal EQ has it per band (v0.19), Maximizer / Clipper must stay linked
   (M/S limiting moves the image), Resonance Tamer / Tone Steady - offer only if asked.
7. Vintage-style modules -> built as Glue (module 07, vintage bus compressor: Bus / Opto / Tube) - DONE v0.24.0
   (below). Skipped as redundant (user rule): vintage tape (Saturation Tape), Pultec low trick (Tonal EQ Low End +
   Bass cut), vintage limiter (Maximizer) - offer only if asked.
8. Blind loudness-matched shoot-out vs TDR Limiter 6 GE / LoudMax / Ozone trial - KIT DONE v0.23.0 (user asked
   to do this before 7): Blind Test fairness check + measurements, manual "Shoot-out" (2 rounds). WAITING on the
   user's listening: they send Score sheet + Answer key; then fix what loses (the measurements say why).
Optional: Listen (delta) on the 6 modules without it - a version for all 11 exists as a stash/patch from
the older branch (claude session 2026-10-12), only if the user asks.
Also open: validation steps 2-3, Auto-Master turning a too-hot mix down, Auto-Master rule for Impact.

## Glue (v0.24.0, 2026-10-13)
dsp GlueCompressor (zero latency): stereo-linked feed-forward, detector = per channel sidechain HP (4th order =
two Butterworths, 24 dB/oct; review find: 12 dB/oct at the 90 Hz default still let a 50-60 Hz 808 duck the vocal
3.7-5.6 dB; glueSc, <= 20.5 Hz off) -> mean square over the character's RMS time, level = louder channel, 10log10(2 ms)
(a sine reads its peak, as Dynamics). Static curve with knee per character; gain smoothed in dB (attack /
release scaled per character; Auto = 60 ms release while gr < ~1 s average - 1 dB, like Dynamics adaptive).
Characters (kVoices): Bus knee 4 dB, RMS 3 ms; Opto knee 10, RMS 10 ms, attack >= 10 ms, release x1.5; Tube knee
18, RMS 20 ms, attack x1.5, release x1.3. No tube harmonics on purpose (would need oversampling = latency;
Saturation covers colour). Output = x * (1 + (g - 1) * mix) * gain; mix / gain glide 20 ms; the whole effect fades
(weight) 20 ms; neutral (ratio <= 1.005 and |gain| < 0.05) or off -> fades out, then running = false = exact
pass-through; starting again = fresh detector. Params hint 13: glueOn, glueChar, glueThr, glueRatio, glueAtk,
glueRel, glueAuto, glueSc, glueMix, glueGain. Chain: after Bass Control, before Dynamics (modules renumbered:
07 Glue ... 12 Maximizer). Meter glueGr (editor hold like dynGr). Auto-Master sets glueRatio 1, glueGain 0.
UI: 9 cells (.knob-row.glue compact), AUTO pill under Release, Learn, chip "GR x dB", chain readout. Tests [glue]
(10 engine + plug-in; the click test uses a 200 Hz tone and proves an unfaded splice is caught - review find:
on trapLike it could not fail). Resonance Tamer Listen (formed before Glue) gets Glue's per-sample gain
(process(..., gainOut) -> monGlueGain; plug-in test: with Glue at -6 dB, listen + master = mix at -6 dB). Learn
classifies the times the character really uses (Opto attack >= 10 ms, release x1.5; Tube attack x1.5, release
x1.3). No Listen for Glue itself (offer if asked).

## Shoot-out kit (v0.23.0, 2026-10-13)
Claude can't run Ozone / TDR / LoudMax (Windows/Mac plug-ins), so the user listens. tools/blindtest:
BlindTestCore.h checkFairness(files, names): the mix = a file with the WORD "mix" in its name (namedAsMix; not
"Mixdown"), left out; the others are masters, matched to the one named "polisher" (shortest such name; else the
loudest); unfair if loudness spread > 0.5 LU or true-peak spread > 0.3 dB (both judged on the 0.1-rounded
value). fairnessText(): no sample letters, so it goes to the console, the score sheet AND the answer key.
ShootoutReport.h analyse(): LUFS / TP / LRA via measure(); Kick punch (< 150 Hz) and Snare punch (1-5 kHz) =
median of band (sample peak - RMS) in 0.4 s blocks over the loud part (blocks within 8 dB of the loudest).
Review find: the first "Punch" (true peak over 3 s - short-term) just tracked the ceiling 1:1 and rewarded
true-peak overs - don't go back. Per band it moves ~1 dB for 6 dB harder limiting; a hard clip keeps snare
punch (it doesn't hear distortion: said in the legend). Tone: band level - LUFS (what the matched test plays;
the power-share version let the 808 dominate), shown vs the average of all samples. Width = side/mid power,
BassW = same < 120 Hz. Auto-Master's ceiling is -1.5 on Loud / Club (-1.0 Stream): the manual tells the user to
give every tool Polisher's ceiling. Tests [blindtest]. Manual "Shoot-out": file names polisher.wav / my mix.wav /
others; round 1 Auto-Master vs Ozone 12 Master Assistant (+ mix); round 2 fresh Polisher Soft Clipper + Drive
(polisher.wav), Clipper off (polisher no clipper.wav), TDR Limiter 6 GE, LoudMax.
Local JUCE build works: JUCE 8.0.15 cloned to the scratchpad, apt-get update + X11 headers (libxrandr /
libxinerama / libxcursor / libxext / libfontconfig1 / libasound2 -dev), cmake -DFETCHCONTENT_SOURCE_DIR_JUCE=
<clone> builds PolisherBlindTest + polisher_plugin_tests (all 58 pass; a new container has to redo this).

## Mid / side: Dynamics + Saturation Channels (v0.22.0, 2026-10-12)
New params (hint 12): dynChannels, satChannels {Stereo, Mid, Side}; Auto-Master sets both Stereo. Saturation:
SaturationParams::channels is part of the slot key (Slot::is(focus, mode, channels)), so a change cross-fades like
Focus / Mode; slotWetFrame runs the curve on (L+R)/2 or (L-R)/2 (channelState[0]'s slot state) and puts the
residual back (mid: +w on both; side: +w / -w); one-channel input + Side = no harmonics. Dynamics: the split runs
on M / S (xin converted per sample, toLR after); only the worked part is detected / compressed / Impact / Sustain,
the other gets unity gains (still through the split's all-pass, so it stays in phase). Domain change: compGoal 0,
when comp reaches 0 switchDomain() converts every Split biquad's z1 / z2 (linear: (p+q)/2, (p-q)/2 and back),
then fades back in (2 x 20 ms). Detectors are NOT reset (review find: a fresh start re-attacked from 0 = an
8.7 dB swell after the fade-in): both channels' RMS / Impact power are set to the louder one, grDb / loudness
keeping carry on; only Impact / Sustain warm up again (up to ~0.2 s). Mono input: domain stays stereo. Solo = whole band (worked part
with its gain); Listen = only what is taken off the worked part. UI: Saturation gets a Channels segCell (6 cells),
Dynamics a pill under the band picker (STEREO / MID ONLY / SIDE ONLY, all bands). Tests [saturation][ms],
[dynamics][ms] (incl. a no-swell check, mono, Solo sum on MID ONLY). UI paramValue() now also knows satChannels /
dynChannels / eqMode / dynImpact / dynSustain / maxBassFirst (Auto-Master's "kept" readouts were blind to them).

## Saturation Highs only / Bass + Highs (v0.21.0, 2026-10-12)
SaturationFocus highs = 2, bassHighs = 3 (satFocus choices appended: saved state indexes keep their meaning;
host automation lanes stored normalised do NOT: an old lane at 1.0 = Bass only now = Bass + Highs). Highs: LR4
high-pass at 4 kHz in front of the curve, bend kHighDriveDb 12 dB earlier, own oversampling (hiStages); only the
NEW harmonics are added: y - g x with g from a running least-squares fit (~3 ms, fitXY / fitXX) - review find:
the plain residual's rounding came out phase-turned and LIFTED loud hats +2.6 dB at 6 kHz (and 15 dB bend aliased);
a complementary split (x - LP) was tried and leaks the vocal into the top band: don't redo. Residual 2nd-order
high-pass at 3 kHz. bassHighs = low + high residuals. Measured: top level unchanged (0.00 dB at 5-16 kHz, Drive
12/18), Harmonics meter (musicLike -1 dB) -50 / -41 / -34 dB at +6 / +12 / +18 (Learn: -40 to -50 = clear sheen),
aliasing (15 kHz -12 dBFS at 44.1 k, tape) -80 dB at +12, -52 at +18. estimateHarmonicsDb handles the new ones
(within 0.2 dB of the meter). Tests [saturation][focus] (3 new) + plug-in test. UI: FULL / BASS / HIGHS / BASS+HI.
NOT YET HEARD by the user.

## Maximizer Bass First + Dither (v0.20.0, 2026-10-12)
TruePeakLimiter::bassFirstStage in front of the main stage, always in the path (latency + kBassLookaheadMs 1.5 ms
= 72 samples at 48 k; plug-in latency up by that). LR4 split at 120 Hz (low + high = all-pass, in phase); when
|low+high| > ceiling and the low band pushes it, low alone is scaled to bring the sample to the ceiling (floor
-12 dB), sliding min + moving average over its look-ahead, release = half the set release; bassFirst (0..1) scales
the cut. Off = exact delay; on/off by park and glide (fade in at the park, glide to 120 Hz, then cut; reverse).
First try (input minus a plain low-pass as "high") made the vocal duck MORE (phase-shifted low band): don't redo.
Measured (808 50 Hz + steady 2 kHz "vocal" driven 4-5 dB over): vocal dip per 808 -3.9 dB plain, -0.9 dB at
100 %; true peak held; switching (50 / 120 / 1000 Hz, 44.1-96 k) no dip/click. Param maxBassFirst 0-100 %
(hint 11, in sliderIds), Auto-Master sets 0. Meter takeMaxBassCutDb -> frame "bassCut" (Learn).
Dither: dsp/include/polisher/Dither.h, TPDF +-1 LSB, rounded onto the 16/24-bit grid, xorshift per channel, no
shaping; param maxDither Off/16/24 (hint 11, comboIds); applied after the limiter on B only (A untouched).
Review fixes: in A / Bass First off the cut lets go in 10 ms (was half the Release: up to 10 s with the all-pass
in A); the limiter also outputs a no-limiting reference through its delay (process(..., gainOut, refOut)) and
the Maximizer Listen uses reference - output (was delayed input - output: heard the split's phase turn as
"taken off", +1.9 dB with nothing limited); switch-in fills the band lines as the split at the park gives
them (no old-audio blip); LoudnessTargeting renders reset() after setParams (start engaged).
Known approximation: Listen of modules before the Maximizer scales by the main gain only (not Bass First's
low-band cut).
Tests: [bassfirst] (6) in test_limiter, test_dither.cpp (3). NOT YET HEARD by the user.

## Tonal EQ mid / side (v0.19.0, 2026-10-12)
eqMode1..7 (choice Stereo / Mid / Side, version hint 10, in comboIds for the relays). TonalEQParams::channels;
a mid band filters (L+R)/2, side (L-R)/2 (filter state [0]), rebuilt L = M+S, R = M-S: the other part is exact.
Channel change glides the band to 0 dB, switches with reset filters, glides back. Mono: mid = the channel,
side = nothing. responseDb (spectrum curve) unchanged (shows the band's move). Auto-Master sets all Stereo.
UI: STEREO/MID/SIDE pill under each EQ knob (cycles), Learn names the part + a TRY MID / SIDE tip.
Tone Steady's stage target (toneTargetAtStage) counts a mid/side band by an estimated part of the energy (side
~5 % below 200 Hz rising to ~25 % above 5 kHz) - review find: it took a SIDE Air boost as whole-mix and fought it.
Tests: [eq][ms] (4) + target test in test_songlistener. NOT YET HEARD by the user.

## Dynamics Sustain (v0.18.0, 2026-10-12)
Per-band "Sustain" (dynSustain1..4, -100..+100 %, hint 9) next to Impact. Followers on Impact's smoothed power,
same attack (Impact's fast), release fast 40 / 25 / 15 / 12 ms vs slow 400 / 250 / 180 / 150 ms; fall = slow/fast dB
minus 1.5 dead band; move = Sustain x 0.5 x fall, faded out between 24 and 36 dB down (no lifting the noise
floor), +/-9 dB, 3 ms smoothing out, 0.5 ms back; zero while the power rises past the fast follower (review
find: the tail gain used to spill onto the next hit, +3.4 dB). Shares the warm-up and loudness keeping.
Measured (808-like 50 Hz notes, 300 ms decay): tail vs hit +4.0 dB at +100 %, -2.9 dB at -100 %, first 15 ms
of each note within 0.3 dB; LUFS within 1 on that sparse line (gating), steady tones within 0.1 dB.
Auto-Master sets it to 0. UI: 9 cells in Dynamics (knobs zoom .86, cells 84 px). NOT YET HEARD by the user.

## Dynamics Impact (v0.17.0, 2026-10-12)
Per-band "Impact" knob (dynImpact1..4, -100..+100 %, 0 = off, version hint 8) inside MultibandDynamics,
so it shares the split, park-and-glide switching and the aux detection split. Per band: each channel's power
smoothed (8 / 3 / 1.5 / 1 ms, loses a steady tone's ripple), louder channel followed fast (4 / 1.5 / 0.8 / 0.5 ms
attack) and slow (60 / 35 / 20 / 12 ms), shared release (120 / 80 / 60 / 50 ms); rise = fast/slow in dB minus a
1.5 dB dead band; move = Impact x 1.0 x rise, +/-9 dB, 0.5 ms smoothing. Loudness kept per band: power with /
without the moves averaged ~2 s, the band turned down/up by the difference (impactKeepDb). Moves add to the
band's dB (so compWeight fades them; the wideband fallback while switching includes them). Measured
(kick-like test beat): +100 % = hits +2.2 dB at the same loudness, +50 % +0.9, -100 % -0.6; steady tones
within 0.1 dB. Meter: takeMaxImpactDb -> frame "dynImpact" (Learn shows "hits up x dB right now").
UI: 8th cell in Dynamics (cells 94 px there). Auto-Master sets Impact to 0 (it plans without it).
Followers warm up after a detector reset (3 x (slow + rms) ms: slow = fast, no moves, no keeping), so switching
on mid-song is not read as a hit (review find; switching test caught it).
Tests: [impact] in test_dynamics + switching case "neutral -> Impact +50 %". NOT YET HEARD by the user.

## 2026-10-11 Auto-Master re-audit fixes (worktree agent; report /tmp/.../reaudit_automaster.md)
- Reference loudness hook vs hook: ReferenceProfile::hookLufs = loudest kHookSeconds (12 s) over the whole song
  (LoudestPartFinder::loudestLufs, BS.1770-gated from 100 ms hops), saved as "hookLufs" (+ "sampleRate");
  referenceLoudness() = hookLufs, or lufs (30 s) for older saves. Target, notes, summary, Learn REF row use it.
- Report's "your mix" = raw input (before Input Trim AND Stem EQ); Input Trim reason names a Stem EQ boost
  (+ Keep Loudness hint); r.analysis.loudness / inputLufs = raw.
- Bass only -> Full fallback by low-end share (bands 0-1 vs genre norm, 6 dB under) instead of harmonics at max
  Drive (was level-dependent: -30 LUFS 808 mix got Full).
- Reference curve: UI shifts displayDb by 10 log10(project rate / file rate) (engine displayRateShiftDb; checked
  vs balanceDisplayCurve within 0.2 dB above 500 Hz; below ~300 Hz at 96k+ the display has too few bins).
- SongListener: silence judged per 100 ms piece (tiny blocks heard exactly as 4096); mono bus = one channel
  (capture passes nullptr), mono window; timeline jumps detected (block start vs last block end, 50 ms):
  SongStats::loudestSpans / timelineJumps, report names the joined places and says whole-song figures include
  repeats; live amLoudEnd / amLoudJump frame props.
- Analysis cancellable: ScopedCancelFlag / AnalysisCancelled (LoudnessTargeting), checked in render/measure
  loops; controller cancel() also stops an analysis; destructor no longer waits up to 60 s. Not sped up
  (decimating at 96k+ would change the landing; measured ~6 / 12-16 / 24-31 s at 44.1 / 96 / 192 kHz):
  UI says "usually 5-15 / 10-30 / 20-60 seconds" and counts, with CANCEL. Pause texts say 4 s after 30 s ends it.
- Texts: Unlimiter reason/note fit the target gap; LOUDER IF YOU WANT only when the target was missed; clipper
  off quotes the Drive it gets; kept tone says "earlier, longer listen". Plug-in alloc counter is per thread.

## 2026-10-10 Match ref (reference-track matching), built by a worktree agent
The footer's "Match ref" pill is real: it opens a file chooser (WAV/AIFF/FLAC/MP3, JUCE_USE_MP3AUDIOFORMAT=1);
plugin/ReferenceTrack reads the song on its own thread in two passes (whole song <= 15 min through
polisher::LoudestPartFinder, then only the loudest 30 s) and keeps polisher::ReferenceProfile (analyseMix of that
part + subVsBassDb + the spectrum display's average curve), never audio; saved as XML attribute "amReference"
(JSON) next to amReport, no new parameters. Auto-Master with a valid reference: tone target = ref bandDb (same
deadbands / strength / limits, same solver), loudness = ref loudest-part LUFS clamped -16..-6 (its tier picks
ceiling / clip rules like a target), Imager toward ref side levels (highs 85-125 %, mids 90-110 %), Mono Below 60 Hz
when the ref keeps stereo bass, LOW END SHAPE note (30-60 vs 60-120 Hz), NOT AS LOUD AS THE REFERENCE note,
masterAnalysis for Learn's REF / MIX / MASTER table. Genre still sets dynamics, saturation, clip share, punch.
Spectrum: dashed yellow curve, shifted by (short-term now - ref LUFS). NOT YET HEARD by the user: ask them to load
a trap reference and A/B with MATCH. Tests: tests/test_reference.cpp, plug-in tests [reference], UI smoke.

## v0.16.0 (2026-10-11): nine features + re-audit fixes
User asked: build the nine "next level" features in order, then re-audit every module. All done:
Match ref, Listen/Solo + MONO/PHONE, Stem EQ Keep Loudness, snapshots S1-S4 + multi-step undo, Saturation
Bass only, genre target line + loudness history, Tone Steady stored target, whole-song Auto-Master listen.
Re-audit (5 measured audits, reports in claude/reaudit-2026-10-10/*.md) -> every A defect, B text and C test
gap fixed by five worktree agents and merged. Key behaviour to remember:
- MATCH: relearns after Auto-Master / new snapshot / project load / RESET (rough at 0.5 s, exact ~3 s); learns
  only from readings that hold B alone; always OFF when a project opens.
- B->A: the limiter keeps limiting its delay line through the switch (no burst). Club ceiling now -1.5 (= Loud).
- Mono Below / Imager / Dynamics switch by "park and glide" (dsp/include/polisher/ParkGlide.h): ~0.15 s
  (up to 0.5 s near 30-40 Hz) instead of a 20 ms hole. Saturation Mode changes cross-fade like Focus.
- Unlimiter Focus Kick/Snap band split joins parked near Nyquist and glides in (~0.2 s).
- Auto-Master EQ model uses the clip's own spectrum; "covered band" only when true. Tone analysed on the raw
  input (before Stem EQ); report's arriving level/peak from the raw input.
- Tone Steady target: offset from bands above 160 Hz (middle half), cuts above 160 Hz capped at Range/2, song
  level stored with the tone (quiet-passage gate), short listen keeps a stored tone only within 3 dB, warning
  "another song?" when the music sits >4 dB off for 10 s. Model Hears = LUFS-weighted shares.
- Reference: hookLufs (loudest 12 s) + file sampleRate stored; old profiles fall back to the 30 s reading.
- Song listener: silence per 100 ms piece, jump/cycle detection with honest report text, mono bus, cancellable
  analysis (UI says 5-15 / 10-30 / 20-60 s by rate).
- UI: Space/Enter never re-press a mouse-clicked button; min window 1120x630; PHONE high-pass 4th order 300 Hz;
  project marked changed on snapshot store / reference load+clear / Auto-Master; undo labels "from -> to".
Not yet heard by the user in Cubase: everything above. Shared Claude Docs manual copy is NOT updated.

## 2026-10-10 module-by-module audit (v0.15.0)
User asked for a module-by-module audit + "next level" suggestions (+ type-in values: done, d054c5c).
Five read-only audit agents measured every module (scratch programs under /tmp/claude-0/audit-*, gone with the
container); then fixes (Imager/Clipper/Tube/host bypass/ceiling texts by me; Bass+Dynamics, Unlimiter, Tonal EQ,
spectral stage by worktree agents, merged). Key behaviour changes to remember:
- Imager and Mono Below: the mid goes through the same all-passes as the split side (no longer bit-exact mid
  while running; mid LEVEL is). Clipper: always-on oversampled path, cross-fades; prepare(nch, sampleRate).
- Punch boosts only low-end jumps that come with a 1-5 kHz click (808 note-ons: 0 dB; a pure sine kick: none).
- Sub Tame waits 0.75 s of low end before cutting; Tone Steady re-learns when 30-160 Hz rises >4 dB for ~1 s.
- Unlimiter: 4 dB/dB lift law with soft knee, max 10 dB x Amount x strength; Kick/Snap lift only their band;
  Squash = true peak + limiter-signature check; hidden param ulSquashSet (hint 5) latches strength from
  Auto-Master; 5 ms look-ahead (latency 240 @48k); Auto-Master keeps it only if >= 1 dB punch survives the target.
- Tonal EQ: matched-magnitude biquads (JS curve same math); 15 Hz 4th-order HP fades in only while Low End boosts;
  Auto-Master solves band gains by least squares over the band-overlap matrix; tone analysed BEFORE Stem EQ.
- Stem EQ FFT 4096 at >=160 kHz (latency ~40 ms at every rate); Model Hears is A-weighted ("what you hear");
  tamer statistics A-weighted (threshold 0.3). Auto-Master vocal level still RAW energy: re-derive the genre
  vocal norms on the user's songs before switching it (note in AutoMaster.h / LoudnessTargeting.h).
- Auto-Master: Loud ceiling -1.5 dBTP (Club/Stream -1.0); clipper dropped when it would clip < 0.3 dB;
  quiet-mix NEED/STEP note; report carries capturedLufs and Learn warns when the playing part is >2 LU louder.
- Host bypass = the "bypass" param (A); tail = latency + 0.2 s.
Open suggestions (not built): delta/listen modes, snapshots + undo, mono/phone checks,
genre target curve on the spectrum, Stem EQ keep-loudness, stored Tone Steady target, low-band-only harmonics,
imager meters at the output, whole-song Auto-Master listen.

## Stem EQ Keep Loudness (after v0.15.0, worktree agent)
Param stemKeep (bool, hint 6): on for new instances; setStateInformation inserts stemKeep=0 into a state
that lacks it, so songs saved before it sound as before. StemEQParams::keepLoudness (engine default false).
Per frame: K-weighted band energy x model shares -> 4x4 share-product matrix, ~2 s average; compensation =
sum(M) / g'Mg (knob moves compensated at once), +/-12 dB, glide 0.1 s on toggle, inside the same STFT.
Measured (bass-heavy synthetic trap mix): every stem +/-6/12 stays within 0.42 LU (raw: up to +10.2 LU).
IMPORTANT finding: at the same final loudness (-9 LUFS) the master balance is identical with or without it
(Bass +6: 808 band +0.95 dB, 300 Hz-16 kHz -4.5 dB both ways): more 808 at equal loudness = less rest. What it
changes at fixed Drive: Maximizer limiting 4.4 vs 8.7 LU (+6), 4.1 vs 13.7 LU (+12); stage TP stays put.
UI: Keep Loudness toggle cell + "Keeping level: -x dB" readout (meter stemKeep), Learn texts for both states.

## Saturation Focus "Bass only" / 808 to phone (after v0.15.0, worktree agent)
Param satFocus (choice Full / Bass only, hint 7, default Full = what old states load as: JUCE default, no
setStateInformation code). Engine: SaturationParams::focus. Bass only feeds the curve LR4-low-passed at 150 Hz,
own 4x oversampling, residual high-passed 2nd order at 70 Hz (no sub added, 808 fundamental untouched, tube DC
gone in ms), added to the same exact dry delay; S bends kBassDriveDb = 6 dB earlier so the Harmonics meter reads
like Full at the same Drive on a trap beat (Tube +6/+12: within 0.6 dB; Tape +6 reads 2.3 dB hotter). Switching: the other path warms up
(~52 ms, unheard, Full re-seeds its tube DC), then a 30 ms raised-cosine cross-fade; only one path runs at rest.
Full = the v0.15.0 algorithm bit for bit (test against an embedded legacy copy). Measured: 2 kHz tone at Drive
+18 THD -156 dB (Full -13 dB); 808 sidebands on a 1 kHz vocal tone -75 dB (Full -8 dB); 45 Hz note Tube +12:
fundamental -0.25 dB, 2nd/3rd harmonics at -22 dB re the note; trap beat Tube +12 Mix 50: -0.05 LU.
Auto-Master: Trap and R&B -> Bass only (falls back to Full when the part heard has almost no low end), same
harmonics targets, lands them within 0.2 dB (test +-2). UI: Focus seg cell, Learn + TRY THIS, chain readout
"· bass". NOT YET HEARD by the user: ask for a phone-speaker A/B (Bass only, Tube, Drive +9, MATCH).

## Whole-song Auto-Master + Tone Steady stored target (after v0.15.0, worktree agent)
Flow: press Auto-Master, play the song; it keeps listening (no stop at 12 s) and finishes by itself when the song
ends (4 s without music, silent blocks OR no blocks wall-clock, after >= 30 s of music), on FINISH / a click from
12 s of music on (before: a click cancels), or at 15 min. dsp polisher::SongListener (new): audio thread, fixed
memory from prepare (~10 MB at 48k): K-weighted 100 ms hop energies (+ DAW timeline time per hop from the playhead,
only while playing), the loudest 12 s window kept as 100 ms pieces from a pool of 2W+2 (recent / best index
lists change hands, no copy; exact re-sum per hop; earliest of equals like LoudestPartFinder), and Tone Steady's
own frame measure (stage FFT size, Hann, ERB bands via new StemEQ::makeBands / bandCentreHz) -> 1 s block
log-means of band-dB-relative-to-frame. toneTarget() = per-band MEDIAN over blocks within 15 dB of the song's
power-mean level (>= 8 blocks). stats(): BS.1770 integrated + EBU 3342 LRA from the hops (match LoudnessMeter
within 0.01 LU on a 2:30 song), loudest part position. AutoMasterController: capture(buffer, hostSeconds)
with a seq_cst busy-flag handshake (takeListener) so the message thread owns the listener after a state change;
listener allocated in start() (message thread); tick() = timer body (tests call it); report gets "listened"
text + "listen" {heard, songLufs, songLra, loudStart/End, loudLufs, fromHost, byItself} + "toneTarget";
dsp summary drops its "Listened to 12 s" head when settings.songSeconds > 0. Mode toneOnly = Tone Steady LEARN
(only stores the tone). A short Auto-Master run (< 30 s) keeps a longer-learned tone; LEARN always replaces.
Tone Steady target: ToneSteadyParams::target (ToneTarget, 64 floats) = stored tone (input-referenced) moved by
the Tonal EQ in front (toneTargetAtStage: EQ response at band centres, recomputed on EQ / target / rate change in
updateLimiterParams, allocation-free). In target mode the stage measures the frame BEFORE the Stem EQ move and
tamer cuts, tsLong = target (no learning, no re-learn), arrangement guard: below 160 Hz |drift| 4->6 dB fades
the correction (808 in/out), elsewhere only lifts fade 6->9 dB (missing parts not faked back; harsh/muddy drifts
still cut). Running mode untouched (no target). Stored as XML attribute "toneTarget" (JSON, format 1) by
plugin/ToneTargetStore (SpinLock; audio thread try-locks in fetch); no attribute = follows the music (old songs).
Undo / snapshots: the history's extra state is now JSON {polisherExtra:1, report, tone} (processor
captureExtraState / restoreExtraState), so the Auto-Master step, LEARN ("Tone Steady: learn the song's tone")
and CLEAR ("Tone Steady: follow the music", processor clearToneTarget) steps and snapshot store / recall all
carry the target; a snapshot's plain report from before restores the report and leaves the target. Measured: chorus rendered from bar 1 vs from the chorus (on the STFT grid) 9e-7 with a target
vs 2e-3 following the music after 20 s; 808 after a 16 s intro: low end -0.0..+0.4 dB; 808 only 15 s of 75:
>= -0.26 dB; a muddy passage still cut -2.2 dB. Off-grid start points still differ slightly (any STFT stage).
UI: listening view in Learn (heard, loudest part so far, FINISH NOW / CANCEL), button text, green bar from 12 s,
Tone Steady Target cell (LEARN / CLEAR, "your song · 2:47" / "following the music") + Learn texts, report lines.
Frame props amMode/amHeard/amLoudAt/amLoudLufs/amCanFinish/amByItself/tsTarget/tsLearnFail; native functions
finishAutoMaster, clearToneTarget, startAutoMaster("tone"). NOT YET HEARD by the user.
## Spectrum genre line + loudness history (after v0.15.0, worktree agent)
Engine: polisher::BalanceCurve (AutoMaster.h) turns 7 band levels into a smooth monotone cubic (pchip through
the band centres, end slopes carried on, 24 dB/oct below 20 Hz) whose nodes are fitted so each band, measured
like analyseMix (mean power per Hz + tilt at the centre), reads its norm exactly (so at the centres it can sit
0.5-5 dB off the raw numbers where the balance is steep: Rock's Low End). balanceDisplayCurve / genreDisplayCurve:
the display's EXPECTED reading for a steady master with that balance in both channels at `lufs` (K-weighting
integrated analytically, KWeighting::powerGain / Biquad::powerGain added; Hann kernel +/- 8 bins, same bins
and +/- 1/12 oct as the display). Checked against shaped noise through spectrumDisplayCurve: live reads
+0.2..+1.2 dB above (the display's fast-rise smoothing), mono-sum display means wide highs read ~1 dB under.
~5 ms per call. Editor native fn getGenreCurve(genre) -> JSON; UI draws it dotted (mint) shifted by
(short-term - lufs) like the reference; hidden by default while a reference is loaded (legend click toggles,
remembered per case in localStorage). Loudness HISTORY view (toggle at the legend's right): 0.5 s points from
the meter frames, 2 min of PLAYED time, master/mix short-term, Maximizer GR from the top (orange past 6 dB),
target line; pauses on the frame's new "playing" flag (Meters::transport set in processBlock; editor also
requires sound within 1 s, standalone = sound present); 3 s settle after play; RESET clears it. Learn: EQ
"Dotted line" item; HISTORY opens its own Learn page (reading + HEAVY LIMITING / SECTIONS FLATTENED tips).
Also fixed: the "Reference" legend entry never hid (CSS display:flex beat [hidden]). NOT YET SEEN by the user.

## 2026-10-10 session (user asked: do all five of the audit follow-ups, one after the other, overnight)
1. Unlimiter header button fixed: it toggled the GLOBAL bypass (A) instead of ulOn. app.js now has one table
   HEAD_POWER of every module's own switch (the Maximizer's button stays the global bypass); ulOn host changes
   refresh it. tests/ui/ui_smoke.mjs (Playwright, mock.js) checks every module's switch flips only its param.
2. Stem EQ model v3 (v0.14.1): all of MUSDB (100 train / 50 held out, tools/stem/fetch_musdb.py), per-stem
   augmentation, synthetic trap 808s (synth808.py: standard + distorted/octave + clean sub) on the bass stem,
   EMA. On 40 untouched songs: plain -14.25 (v2 -14.28, static -13.88: v2 ALREADY beat static there; the old
   "= static" was 6 songs); with 808s v3 beats v2 by 3.3-4.8 dB on the Bass knob and beats static on every
   set (v2 lost to static whenever an 808 played). Full table + recipe: tools/stem/README.md "Model v3".
   The user's 13 songs were NOT available (scratchpad gone): v3 never saw them. ASK the user to try Stem EQ
   Bass on a trap song with 808s (v3 vs v2 = v0.14.0 build). Vocal readings match v2 (-0.07 dB), so the
   genre vocal norms stay. Ideas not tried: own songs back in (teacher-labelled), bigger model.
3. Release polish: README at v0.14 + requirements + validation section; COMPANY_WEBSITE (example.com) removed;
   basic fallback editor shows a WebView2 notice + GET WEBVIEW2 button (Windows); manual install note.
4. Validation: tests/test_validation.cpp + tests/ReferenceTruePeak.h (independent 16x meter: Maximizer holds
   its ceiling on tones to 20 kHz; on hard-clipped audio it sits at the ceiling by BS.1770 and within ~0.9 dB on
   a wideband reconstruction -> why -1 dBTP is the default), more EBU 3341/3342 cases. tests/plugin/
   (polisher_plugin_tests, juce_add_console_app, POLISHER_HEADLESS): block sizes 1..4096 + random, offline =
   realtime, latency at 44.1-192k and in bypass, sample-rate change = fresh, no operator-new on the audio
   thread, state round trip (and an older state without a new control -> its default: JUCE does this),
   automation torture (true peak), double = float, Input Trim. FOUND + FIXED: prepareToPlay set module params
   after prepare -> Bass/Dynamics/Imager/spectral faded in from neutral over ~0.3 s on load/export start; now
   params go in first (and TonalEQ only arms "land instantly" when it had no params yet). ASan+UBSan: engine
   tests clean (CI job, PRs/manual only to save minutes). tools/blindtest = PolisherBlindTest.exe (in the
   Windows artifact, BlindTest/): drag 2-8 exported masters on it -> loudness-matched (down only, no clipping),
   shuffled Sample A/B/..., Score sheet + Answer key. Manual: "Blind test" section.
5. Input Trim (v0.14.0, param inTrim -24..0 dB, hint 4): at the very start of the chain (after input meter,
   spectrum tap, Auto-Master capture; off in A). Auto-Master: if Drive 0 still overshoots the target by more
   than 0.3 LU, sets trim (0.5 dB past the minimum) and re-decides everything (<= 2 refinements); report quotes
   the mix as it arrives. Knob on the Maximizer screen + Learn; manual updated.
Two fresh-eyes review agents ran (items 1/3/4 and 5); all real findings fixed (plug-in test app crashed on exit
from a static JUCE initialiser; Windows MSVC compile error in BlindTest; mono files 3 dB loud in BlindTest; false
"-24 dB limit" text; DIMINISHING RETURNS counting the trim). One claim (stale trim from old presets) was
checked and is not a bug in JUCE 8.0.15 -> pinned by a test instead.
CI NOTE: from the 6722dd0 push on, GitHub Actions jobs fail in 2 s without a runner (runner_id 0, no log),
also on re-run: almost certainly the private repo's Actions minutes / spending limit. Everything up to
6417e09 was green on Windows incl. pluginval 10 + VST3 validator; later commits verified locally (Linux).

## Status: v0.13.0 — eleven modules (Unlimiter new, slot 01); Auto-Master sets all but Stem EQ (suggests vocals)
Chain: Unlimiter -> Tonal EQ -> Stem EQ / Tone Steady / Resonance Tamer -> Bass Control -> Dynamics -> Stereo Imager -> Saturation -> Drive -> Soft Clipper
-> Maximizer (+ MATCH gain at the very end). Engine tests: 73 cases
(`cmake -S . -B build-tests -DPOLISHER_BUILD_PLUGIN=OFF && cmake --build build-tests && ./build-tests/tests/polisher_tests`).

What landed 2026-09-30 / 10-01:
- Auto-Master refuses a single instrument (Polisher on a track instead of Stereo Out) and says how to fix.
- MATCH never boosts; turns the louder side down; gives a clipping original (A) headroom.
- Dynamics (4-band) and Saturation (tape / tube / clip, 4x oversampled) in the plug-in with UI + Learn.
- Saturation Drive calibrated on the user's song; harmonics meter averages energy (honest reading).
- Auto-Master sets Dynamics (per-band glue, thresholds found by running the compressor), Stereo Imager
  (opens narrow highs only, mono-safe) and Saturation (mode by genre, Drive by harmonics target;
  Trap / Balanced target -25 dB = the user's favourite, Tube +12 / Mix 50 %).
- "Checked · kept" when Auto-Master looked at a module and chose no change.
- Learn rule: every warning carries "Do I need to fix it?" + numbered "How" steps; "No" answers show
  calm (blue), not red. Auto-Master notes use NEED: / STEP: lines; a test enforces it.

## User manual (2026-10-09) — STANDING RULE: keep it in step with the plug-in
Source: docs/manual/polisher-manual.md (plain language, ranges taken from the code). Bundled into the plug-in
(Quick Help -> OPEN THE FULL MANUAL; rendered offline by a small Markdown reader in app.js). Shared copy:
Claude Docs page https://claude.ai/code/artifact/3bf99dd7-1111-4be3-884d-d787ae49506c (update both).
Whenever a control, range, default, module, Auto-Master rule or UI behaviour changes, update the manual in the
same commit. The build stops if the manual's "Version x.y.z " line doesn't match the CMake project version.

## The user
Mastering novice, Cubase on Windows, headphones. Tests by screen recording (audio via headphones held
to the mic, or no audio) — trust the plug-in's own meters over recorded audio. Wants momentum
("you make the best choice"), plain language, honest assessments, and a plan with every warning.
Their test song: Trap / Hip-Hop, mix pre-gained -6 dB into Stereo Out (input about -17 LUFS,
peaks about -1 dBTP); Auto-Master lands about -9.7 LUFS (stops short of -9 to protect drum peaks).

## Quality bar (standing)
Measured (tests), clean internals (double precision, oversampled nonlinearities, no audio-thread
allocation), fresh-eyes review by a separate agent before shipping anything significant, heard
(user test with MATCH), and later proven in blind loudness-matched shoot-outs vs Ozone 12 and others.

## Stem EQ (requested 2026-10-01; UI slot in v0.10.6; model work in progress)
Module 02 in the chain (after Tonal EQ): per-stem EQ for vocals / drums / bass / other.
Spike done: HT-Demucs splits the user's song well (user: stems good, a little drum bleed in "other");
too heavy for live use (needs ~8 s chunks, 2-4 cores). Decided design (see tools/stem/README.md):
small band-share model (conv + GRU, ~250k params, ~40 ms latency, plain C++ inference, no ONNX)
distilled from HT-Demucs. Oracle ceiling is good (+/-6 dB moves within about -20 dB of ideal).
Training pipeline (tools/stem: common.py, prep.py, model.py, train.py) works; smoke test on the
user's one song: loss 0.033 -> 0.013 in 600 steps.
Data (user chose "Both"): (a) MUSDB18-HQ from HF dataset danjacobellis/musdb18HQ (27 GB parquet,
non-commercial licence: fine while Polisher is free; keep an own-songs-only model if it is ever
sold); (b) 20-40 of the user's own songs, teacher-labelled (clean licence).
2026-10-01 (2nd session): network reaches us.aws.cdn.hf.co; htdemucs_ft downloads and is now the
default teacher. tools/stem/musdb.py unpacks shards (one row = one stem file; songs can straddle
shards; test split -> val_*). Subset in progress: train shards 14-17,21,22,27,28,30,32 + validation
12,13,16 (~4.5 GB). Session data is ephemeral: re-download in a new session.
User uploaded 13 own songs (masters, trap/hip-hop; Gallas held out as val_; Jay + Mom have no drums).
808 rule (prep.low_end_to_bass, teacher songs only): below 120 Hz, vocals/other -> bass, low hits
>= 0.3 s and sustain under kicks -> bass, short hits stay drums. User checked Bubba by ear: correct.
First real run (112 songs, 12 own at 35 % of draws, 20k steps, 87 min): evaluate.py (+/-6 dB move
error vs ideal, dB, lower is better), 7 held-out songs avg: static EQ (true song-average shares)
-14.5, model -14.4, oracle -20.4.  Gallas: static -13.8, model -15.1, oracle -18.6.  Training songs:
static -13.7, model -15.6, oracle -17.9 -> the model memorises songs; it does not yet track the
time-varying part on new songs.  val-musdb best at ~4k steps.
Run 2 (remix augmentation from per-stem mid/side energies; container restarted at step 10.6k, best
checkpoint step 7.6k): 7 held-out avg static -15.0, v1 -14.4, v2 -15.2, oracle -20.4; Gallas static
-13.8, v1 -15.2, v2 -15.2, oracle -18.6.  Val loss 0.152 -> 0.125 but moves only ~0.8 dB better:
still about a best-possible static EQ.  Likely limit: input is only 64 band energies (no harmonic
detail to tell a voice from a guitar in the same band).  Next: richer input (per-bin log spectrum,
conv over frequency), keep 64 output bands.  Teacher stems of the user's 13 songs are saved
(KEEP_STEMS) in the session scratchpad; MUSDB needs re-download (~5 min) + prep in a new session.
Experiments 2026-10-02 (7 held-out avg / Gallas, dB; static -15.0 / -13.8, oracle -20.4 / -18.6):
  coarse, no remix, 6k: -14.5 / -14.7    detailed input (192 bands), no remix, 6k: -14.2 / -14.9
  coarse + remix, 6k: -15.1 / -14.9      bidirectional (whole-song context) + remix, 6k: -15.4 / -15.1
  -> input detail, look-ahead and remix each move < 1 dB; all near a static EQ.  Next check: score
  the HT-Demucs teacher itself with the same metric vs true MUSDB stems (realistic ceiling).
  Done (teacher_score.py, 6 MUSDB held-out): HT-Demucs -17.9 vs ours -15.3, static -15.2, oracle -20.7
  -> ~2.5 dB real room.  Smoothing our shares over time makes it worse (-13.9 at 0.4 s).
  Bigger model (HIDDEN=256 LAYERS=2, 1.1M params, 6k steps): better val loss (0.130) but move test
  unchanged (-15.2 / -15.2) -> the share loss rewards quiet bands the move test barely weighs.
  LOSS=move (trains on the move error itself): worse, -14.1 / -14.4; train reached -21..-27 dB vs
  val -14 -> it is a generalisation limit (~110 songs), not the loss, size, input or look-ahead.
  All variants sit at about -15 dB = the best static EQ that knew the true song-average shares.
  Listening test (render.py, Gallas 1:00-1:20, vocals +6): user heard our model's vocals at the
  same level as the ideal, no odd sounds.  DECISION: research done, ship model v2 (share loss, remix,
  HIDDEN 128, 1 layer, 247k params; best checkpoint of the 16k run, step 7.6k).  Keep a copy of
  stemnet_v2.pt in the repo (tools/stem/models/) - the scratchpad does not survive.
  C++ engine done (dsp/src/StemEQ.cpp + StemNetWeights.h from export.py; 7 tests, 80 total pass):
  C++ shares match PyTorch within 2.4e-6, exact delayed pass-through at 0 dB / off, equal gains =
  plain gain (3e-8), bass +6 lifts a 110 Hz tone 5.85 dB vs 0.76 dB for the rest, no clicks,
  latency 1792 (3584 at 88.2k+), ~3 % of one core at 48 kHz stereo.
  Plug-in done: params stemOn / stemVoc / stemDrums / stemBass / stemOther (version hint 2), chain
  slot after Tonal EQ, latency reported, Stem EQ screen + 'Model Hears' meter + Learn, Auto-Master
  hears the mix with the user's Stem EQ and keeps it.  Review agent: no high-severity bugs; fixed
  Learn update rate, silent meter, meter race (CAS), stale meter on editor reopen, params before
  prepare.  Left as known: 88.2k+ features ~3.5 dB hotter than training (NFFT 2048); mono input
  gives side features at the floor; Auto-Master applies Stem EQ before Tonal EQ (approximation).
  User test (Bubba, 2026-10-02): Vocals +3 / Bass +3 pulled forward as expected.  Their earlier hot
  input (+9.8 dBTP) came from their old chain (ZL EQ, Magneto II, Compressor, Velvet, Limiter) still on
  Stereo Out before Polisher: told them to bypass it for demos.
  Auto-Master Stem EQ suggestion (user asked): vocals only (drums / bass / other vary too much with the
  arrangement), measured by the model on what Auto-Master heard; genre usual levels (trap / R&B -3 dB
  from the user's 13 songs, median -2.8; others are starting points); suggest when > 1.5 dB low or
  > 2.5 dB loud, max +/-3 dB; shown in the report and Stem EQ Learn with an APPLY button; never applied.
  Quick Help has Stem EQ; version 0.11.0.
  Offered, not done: Auto-Master turning a too-hot mix down (Drive can't go below 0 dB, so a +10 dBTP
  input overshoots the target).
Next: download MUSDB (a subset first), prep, train ~20k steps, validate on held-out songs, try to
cut drum bleed in "other" (htdemucs_ft teacher failed to download here: retry with Full network),
then C++ engine + exact-passthrough tests, params/UI/Learn ("other" cuts touch drums a little),
Auto-Master hooks, review agent, user listening test.

## Next, when the user asks (paused 2026-10-01: "good for now until bugs or add-ons")
1. Pro EQ: mid/side per band, linear-phase mode, dynamic EQ bands (harsh 3-5 kHz, boomy lows).
2. Maximizer: transient-aware / multiband modes, codec preview, dither for 16-bit exports.
3. Match ref: load a reference song, match tone / loudness / width (replaces genre curves).
4. Blind shoot-out vs Ozone 12 Advanced and competitors; fix what loses.
5. Optional: Auto-Master opens highs a little for Trap even when already fairly wide (user may want).
Housekeeping: repo private (due after Oct 1), GitHub 2FA by Nov 4 2026, Actions Node 20 warnings,
"Polisher" trademark search, rights to AI-rendered art, code signing / notarization before release.

## Tone Steady + Resonance Tamer (v0.12.0, 2026-10-02)
User asked for Ozone-style Stabilizer / Clarity; our own names (Ozone trademarks). Both run inside the
Stem EQ STFT (no extra latency), chain slots 03 / 04. Resonance Tamer: peaks over the +/-0.3 oct mean
power (40 ms smoothed) above a Sensitivity threshold, cut by Amount; Focus Full / Boxiness / Harshness.
Tone Steady: 64-band short (Speed) vs 10 s long-term dB balance, 1 dB dead band, cuts <= Range, boosts
<= Range/2; silence / quiet frames never update the reference (review fix: stopped transport used to
flatten the mix for ~20 s). Auto-Master measures both at full strength and sets them (Resonance Tamer
off on Bubba / Schaf, 45-60 % Boxiness on Addie / Dean; Tone Steady 40 % on all four).
Sent the user A/B clips (Addie, Dean: off vs Auto-Master's settings, level-matched): B trims
400-650 Hz ~2 dB, 808 range < 0.5 dB. User's ears: B "lessened some of the high pitched
frequencies" (no complaint about 808 / vocal body). Measured: Addie B was -0.6 dB at 4-8 kHz and
-1.0 dB at 8-16 kHz (Tone Steady, not the tamer, whose Focus was Boxiness); Dean's top end ~0.
DONE 2026-10-02 (user: "go with your pick"): above ~2.5 kHz Tone Steady's short-term average is 2 s, dead
band 3 dB, cuts capped at Range/2; band averages freeze in silence. Test: busy trap hats keep their top
(was -0.7 dB, now 0.0 at all speeds); a harsher section is still cut. A/B clips NOT re-rendered (user songs
not in this session) - ask the user to A/B Addie in the plug-in.
(Old note:) ask whether the duller top is wanted; likely fix: keep Tone Steady from
cutting the top unless that band truly drifts (e.g. no cuts above ~4 kHz from short-term hat / cymbal
bursts: longer short-term average or a larger dead band up there), re-render the A/B, ask again.
Clips were rendered before the silence fix (e5d4bb6); Dean's tamer now caps at 60 %.

## Next session quick start
- Read this file. Branch claude/gracious-wright-tgs0no. Pushes build Windows only; Mac on request
  (Actions -> Build & Test -> Run workflow, or ask Claude).
- Session scratch data (MUSDB, teacher stems, venv) does not survive; tools/stem/README.md has the
  steps to rebuild. Model v2 is in tools/stem/models/stemnet_v2.pt.
- Open items: Tone Steady top-end dulling (above); Auto-Master turning a too-hot mix down (offered,
  not done); repo private (user doing it); Pro EQ / Maximizer modes / Match ref / shoot-out list below.

## Unlimiter (v0.13.0, 2026-10-02; user asked for an Ozone-Unlimiter-like "undo" for squashed beats)
Module 01 (before Tonal EQ). dsp/src/Unlimiter.cpp: 5 ms RMS detector (max over channels, Focus filter:
Full / Kick < 150 Hz / Snap > 1 kHz), fast follower held 25 ms + 80 ms release, slow follower 50 ms attack
falls with it; lift = 6 dB per dB of rise beyond 1.5 dB x Amount x squashScale, max 12 dB, lets go over
Length (5-50 ms, default 15); wideband gain, 1.5 ms look-ahead (latency 72 @ 48k). Squash = sample peak
minus RMS over the last 3 s (blocks above -60 dBFS). squashScale: 1 at <= 8.5 dB, 0 at >= 12.5 dB, so
open mixes are never touched (the user's own mixes, -17 LUFS / -1 dBTP, should read ~13: CHECK on a real
song). Calibration is from synthetic tests only (beat pushed 14 dB into a 30 ms limiter gets ~3/4 of its
hit contrast back). Auto-Master: measures Squash on what it heard; scale >= 0.25 -> Amount 50/75/100 by
intensity + a NEED/STEP note; the rest of the chain is set for the restored mix. Params ulOn / ulAmount /
ulLength / ulFocus (hint 3), meters ulBoost / ulSquash. UI: chain note moved to the top of Quick Help,
11 rows fill the panel. NEXT: user test on a squashed beat (MATCH A/B); confirm Squash readings on the
user's own mixes and on a released master.

## Validation (2026-10-03): step 1 of the "prove it's top tier" plan DONE
CI (Windows) now runs pluginval at strictness 10 (max) + Steinberg's VST3 validator (built from the VST3
SDK, cached). Run #62: pluginval SUCCESS, VST3 validator 537/537 (the one earlier failure was the
unnamed program -> getProgramName returns "Default"). CI bug found and fixed: pluginval.exe is a GUI app,
so pwsh didn't wait for it and a failure showed green; now Start-Process -Wait -PassThru.
Next steps the user agreed to (planned for after credits reset Sunday): 2) EBU Tech 3341/3342 loudness
compliance files + true-peak worst cases as tests; 3) sanitizer builds (ASan/UBSan/RealtimeSanitizer) +
block-size / offline-vs-realtime invariance; later competitor comparisons (user renders TDR Limiter 6 GE /
LoudMax / Ozone trial in Cubase) and blind loudness-matched listening. The user does NOT own Ozone.

## Where the MAIN thread paused (2026-10-03): waiting for the user's credits to reset (Sunday)
Done this session: Tone Steady top-end fix, Unlimiter (v0.13.0), review fixes, CI validation step 1 (green).
Resume here with validation step 2 (EBU 3341/3342 + true-peak tests), then step 3 (sanitizers + block-size /
offline-vs-realtime). Open questions for the user: Unlimiter listening test on a squashed beat; Squash
readings on their own mix and a released song; A/B Addie for the Tone Steady fix.
A separate UI thread was started (2026-10-03) for UI work on the same branch: pull before pushing.

## v0.26.0 The suite link: Mixology hands over the mix, sees Masterology's goal (2026-10-14)
- The user asked whether Voxology, Mixology and Masterology talk; Mixology's M6 adds it. One named shared block per host
  process, "VoxMixMasterSuite.v1.<pid>": `dsp/include/suite/SuiteLink.h` + `dsp/src/SuiteLink.cpp`, THE SAME FILES in all
  three repos (Mixology, DK7602/mixology, is the master copy: change there, copy here; bump kLayout if the memory changes).
- The processor now has a 4 Hz juce::Timer -> updateSuite() (public, the plug-in tests call it): claims a master slot,
  publishes goalName (handoff::targetName: Streaming / Loud release / Club, or "Matching <ref>" with referenceLoudness
  clamped to kRefMin/MaxLufs while Match ref is loaded), targetLufs, genreName, ceiling, input integrated LUFS, version
  (JucePlugin_VersionCode; the headless tests get POLISHER_VERSION_CODE from tests/CMakeLists.txt). Reads Mixology's
  MixInfo (style key / name, peaks, LUFS, tone low / low-mid / presence / air vs the style, flags analysed / mono / limited).
- polisher/MixHandoff.h: genreForMixStyle (Mixology genre key -> amGenre: hiphop/trap 0, rnb/gospel 1,
  pop/worship/latin/afro 2, electronic 3, rock 4, folk/country/jazz/cinematic 5, else -1), targetName.
- UI: frame.fromMixology -> M.fromMixology; Learn (module view) adds FROM MIXOLOGY (bottom), or at the top when there is
  something to do: a different genre (button USE <GENRE> (MIXOLOGY'S STYLE) sets amGenre), mono mix, Mixology's limiter.
  mock: window.__polisherMock.setMixology(h); ui_smoke checks it.
- Local Linux builds need NEEDS_WEB_BROWSER TRUE in plugin/CMakeLists.txt (gtk headers); not committed (CI is Windows/mac).
- Checked with the real plug-ins: Mixology's linkcheck (4th argument Masterology.vst3) sees "Loud release, -9 LUFS,
  ceiling -1", follows a target change to Streaming -14, and nothing after removal.
- Live manual copy (Claude Docs 3bf99dd7...): add the same "With Voxology and Mixology" section and the version line.
- Local note: under ctest -j8 on a busy machine "closing the plug-in while it analyses" once took > 2 s (passes alone and at -j3).
- v0.26.0 CI green: run 38657259925 (Windows + UI smoke).

## v0.30.0 Waits for Mixology (2026-11-03, with Mixology 0.24.0 and Voxology 0.53.0)
- No plug-in feedback loop: Mixology sets suite::MixInfo::changing (bit 3, layout stays 4) while a plan applies and
  for 4 s after any of its processing changes. PluginProcessor's suite tick -> AutoMasterController::
  setMixologyChanging; autoTick pauses "mixology" (after "closed"): cancels a running check, ++aaSession, drops
  fresh / aaEdits / freshInfo, stopWatching; listening restarts fresh once the flag clears. editsLive() excludes it;
  Learn's status text "Waiting for Mixology". Voxology 0.53 leaves the vocal's level to Mixology (the only real loop:
  Balance moving music faders that feed Voxology's post-fader side-chain).

## v0.30.1 HD logo (2026-11-03)
- The user found the header logo poor quality: the 840 x 265 cut-out from the mock-up was soft (compression smear).
  tools/art/upscale_logo.py rebuilds it with Real-ESRGAN x4plus in plain numpy (no PyTorch: reads the .pth zip
  itself), colour premultiplied + alpha as its own pass, 4x then Lanczos to 2x: plugin/ui/assets/logo.webp is now
  1680 x 530 (271 KB). The original stays in tools/art/logo_source.webp (outside ui/assets, so not bundled).

## Sonicology Rack, stage 2 (started 2026-11-16; Mixology's RESUME-HERE "NOW: Sonicology Rack, stage 2" leads)
- Step 1 (the plumbing: requests from a Rack view to the plug-in that owns a module) built in Mixology; RackLink.h /
  .cpp / test_rack_link.cpp copied here unchanged (layout 2; Unit gained lock + generation with defaults, so
  polisher/RackUnit and the processor compile as they are). [rack] tests pass here. Step 3 wires serve() into the
  processor's Rack publishing (lock while Auto-Master runs). No manual change (nothing the user sees yet).
- Step 2 built (2026-11-16): every Rack knob names its parameter (Value::key; steps for choices), modules switchable
  (switchOf: "mas.glue" -> "glueOn"); polisher::rackunit::fromKnob() turns the Rack's 0..1 back into the
  parameter value in its units (one knob table, kKnobs). Dynamics bands and the Targets shown only. Glue Ignore
  Lows' knob now follows the host's curve (90 Hz centre). Tests check every key exists in the parameter code.
- Step 3 built (2026-11-16), Masterology 0.32.0: the Rack's knobs and switches work here. applyRack (fromKnob /
  switchOf -> plugin/RackHost.h, shared: one host gesture per drag), rackLock (Auto-Master listening / analysing),
  a 25 Hz rackTimer while a Rack is open (main timer 4 Hz), rackRequest / rackAnswer native functions, app.js passes
  request / answer to the Rack. Manual's Rack section + the Claude Docs copy updated. Not in a DAW yet; Beta 16.

## NOW: Sonicology Rack, stage 1 (planned 2026-11-14; steps 1 - 3 built 2026-11-15; next: step 4)
- The plan lives in Mixology: docs/rack/RACK-PLAN.md (branch claude/mixology), with the concept art in docs/rack/concepts.
- A view inside all three plug-ins (a RACK button in Masterology's top bar next to the gear and ?: the only change to
  its locked look) that shows every Sonicology plug-in's modules per track and how they work together. Masterology's
  part in stage 1: publish its 12 modules, Input Trim, target and ceiling into the new shared block RackLink (same files
  in all three), serve the shared rack.js / rack.css, the RACK button. Its manual gets a Rack section (and the Claude
  Docs copy with it).
- Step 2 done (2026-11-15): dsp/include/suite/RackLink.h, dsp/src/RackLink.cpp, tests/test_rack_link.cpp copied from
  Mixology (the master copy; the suite's shared-files job checks they match), in this repo's dsp library and tests.
  Nothing in the plug-in used them in step 2.
- Step 3 done (2026-11-15): dsp/include/polisher/RackUnit.h + src/RackUnit.cpp (the 12 modules; tests in
  tests/test_rack_unit.cpp), published from PolisherAudioProcessor::publishRack (tick(); its own meter copies taken in
  publishMeters; starts / stops with prepareToPlay / releaseResources). Next: step 4 (the RACK pill before the gear,
  serve rack.js / rack.css / art, getRack()).
- Step 4 (2026-11-16): the RACK pill before the gear (index.html #btn-rack, styles.css: trimmed to fit; the header
  row is now full, so the logo gives up a little width, never below its min-width; ui_smoke's header check allows the
  empty spacer), getRack / getRackTheme / setRackTheme in PolisherWebEditor.cpp (rack::viewJson, opens on the
  master), rack.js / rack.css / ui/rack/ from Mixology (shared-files job), mock.js answers the Rack in the preview.
- Masterology 0.31.0 (2026-11-16, step 5): the manual's "Sonicology Rack: your whole suite in one view" section (the
  Claude Docs copy updated too), version, README. Goes out in Sonicology Beta 14 with Voxology 0.55.0 and Mixology 0.26.0.
  Beta 14 built 2026-11-16: Mixology's Sonicology suite run 43876865629 (label "Beta 14", version 0.14.0), all green.
- Masterology 0.31.1 (2026-11-16, Beta 14 feedback: light liquid glass flat, knobs appearing / disappearing, the Rack slow): the
  shared rack.js / rack.css / light liquid art / RackLink from Mixology (details: Mixology's RESUME-HERE), getRack(track)
  asks only for the shown track's details. Goes out in Sonicology Beta 15 with Voxology 0.55.1 and Mixology 0.26.1.
  Beta 15 built 2026-11-16: Mixology's Sonicology suite run 43896548580 (label "Beta 15", version 0.15.0; Mixology
  0.26.1 89c9c01, Voxology 0.55.1 d32231c, Masterology 0.31.1 6f9ab1e), all green, both installers. Build & Test:
  Mixology 43896414539 green; Voxology 43896452035 and Masterology 43896463325 green on Windows (+ UI smoke), their
  ASan jobs ran on after. Next: the user checks the Rack again in Cubase.
- Masterology 0.33.0 (2026-11-17, Sonicology Beta 18: the Rack audit's fixes, docs/rack/AUDIT-2026-11-17.md in
  Mixology): shared RackLink layout 3 / RackHost.h / rack.js / rack.css from Mixology (details: Mixology's
  RESUME-HERE). Here: a fast Rack timer only while a Rack shows the master; applyRack takes Change::reset;
  getAutoMasterReport / getAutoAnalyze / getReference return objects (rack::host::jsonObject; app.js jsonText());
  getRack returns base64; the window grows while the Rack is open (rackWindow native) and resized() doesn't
  remember that size (`rackWindow.big`). Manual: the Rack section (wheel, double-click, fixes, automation, bigger
  window); the Claude Docs copy updated. Tested here: [rack], the full suite, the UI smoke test; editors compiled
  against JUCE. mock.js knows rackWindow.
- Masterology 0.34.0 (2026-11-17, Sonicology Beta 20): the Rack's BYPASS reaches Masterology's bypass (Change::power in
  applyRack). Shared RackLink / rack.js / rack.css from Mixology (the Rack's UNDO / REDO, A / B, BYPASS: Mixology's
  RESUME-HERE). Manual (and its Claude Docs copy): the Rack's top-bar tools.
- Masterology 0.35.0 (2026-11-17, Sonicology Beta 23): shared rack.js / rack.css from Mixology (the Rack's SESSION page,
  gain staging in the Rack Coach, TURN ON HERE: Mixology's RESUME-HERE). No Masterology code changed. Manual (and its
  Claude Docs copy): the Rack section.
- Masterology 0.36.0 (2026-11-17, Sonicology Beta 24): shared RackLink / rack.js / rack.css from Mixology (Change::save,
  Link::shownTracks; the track's fader in the Rack, SAVE on Voxology's row, the Link's RACK button: Mixology's
  RESUME-HERE). applyRack refuses a save (only Voxology keeps chains). Manual (and its Claude Docs copy): the Rack section.
- Masterology 0.37.0 (2026-11-17, Sonicology Beta 25): shared rack.js from Mixology (the insert-order check: Mixology's
  RESUME-HERE). No Masterology code changed. Manual (and its Claude Docs copy): the Rack section.
- 2026-11-18 CI: the Windows job had failed to build polisher_plugin_tests since Beta 17 (c9c9a4a): the shared RackHost.h
  named juce::WebBrowserComponent, and that target builds the processor with POLISHER_HEADLESS and JUCE_WEB_BROWSER=0.
  RackHost.h now has viewResource only `#if JUCE_WEB_BROWSER` (c06202d; same file in all three repos); the build passes
  again. The plug-ins and the installers were never affected (they build with the web view). Beta 25 installer green.
- Masterology 0.38.0 (2026-11-18, Sonicology Beta 26): shared RackLink (layout 4: `Unit::report`, `Change::coach`) and
  rack.js (the COACH page for a vocal, through Voxology: Mixology's RESUME-HERE). No Masterology code changed (it never
  sends or answers coach requests yet; the Coach for the master comes later). Manual (and its Claude Docs copy).
- 2026-11-18 CI (run 44228939356, 7118eb9): Windows failed ONE plug-in test, "the host's reset clears the look-ahead
  audio": right after reset() a silent block came out with 0.247 on the RIGHT channel only (left 0). Masterology's
  audio code is unchanged since Beta 20 (d078f7c); the plug-in tests only build on Windows again since c06202d, whose
  run passed it. Built polisher_plugin_tests on Linux (POLISHER_BUILD_PLUGIN=ON, apt X11 dev headers): 60 / 60 pass;
  valgrind shows nothing from Masterology (its only report is JUCE's vector min/max reading the test buffer's tail).
  So intermittent and Windows only; suspects: something time- or thread-dependent, or memory MSVC leaves uninitialised.
  Re-running the job to confirm; not in the plug-ins' sound path change of Beta 26 (only RackLink / rack.js).
- Masterology 0.39.0 (2026-11-18, Sonicology Beta 27): shared rack.js (the COACH / MODULES / SESSION pages rebuild only
  when what they show changes; this plug-in's Dynamics readings, which move all the time, change in place). No
  Masterology code changed. Manual (and its Claude Docs copy): version.
- Masterology 0.40.0 (2026-11-18, Sonicology Beta 28): shared RackLink.cpp / rack.js (the COACH page on Mixology's
  tracks). No Masterology code changed. Manual (and its Claude Docs copy). Next (Beta 29): the Coach for the master.
- Masterology 0.41.0 (2026-11-18, Sonicology Beta 29): the Rack's Coach on the master. polisher::coach::planJson
  (dsp MasterCoach.h / .cpp), polisher::ScopedPace (LoudnessTargeting: the analysis rests 8 ms per 20 ms of work while
  the song plays; same decisions, tested), AutoMasterController plan mode (startPlan / applyPlan / discardPlan /
  planUndone; the job renders the loudest 12 s through the plan and measures it), PluginProcessor: Change::coach steps
  plan / finish / cancel / apply / undo / discard, coachReport in Unit::report (full publishes only); RackUnit knobs
  amGenre / amIntensity / amTarget. Tests: test_master_coach.cpp; plug-in test "Coach (the master): ..." through the
  real Rack link. Manual (and its Claude Docs copy, rev 181). (Mixology's RESUME-HERE has the rest.)
- Masterology 0.42.0 (2026-11-18, Sonicology Beta 30): the Coach after APPLY compares Auto-Master's plan with the
  settings now (AutoMasterController: current values + ranges per chainValues id, captured on the message thread;
  coach::planJson's changedIds: "same" per module, "changes", "upToDate"; coach::rackKeyOfParam). The plug-in test now
  also runs ANALYZE AGAIN after APPLY and expects upToDate with 0 changes. RACK pill without the emblem (62 px, as
  before). Manual (+ Claude Docs copy): "After APPLY", the Link's RACK. (Mixology's RESUME-HERE has the rest.)
- Masterology 0.43.0 (2026-11-18, Sonicology Beta 31): shared rack.js / rack.css (WHAT TO FIX FIRST on the SESSION
  page). No Masterology code changed. Manual (+ Claude Docs copy). (Mixology's RESUME-HERE has the rest.)
- Masterology 0.44.0 (2026-11-18, Sonicology Beta 32): the Coach's PREVIEW and a review of Betas 26 - 31 (details in
  README's Beta 32 row). AutoMasterController preview API + setQuietly (no gestures: SettingsHistory records gestures),
  currentChain hook (PluginProcessor::currentChain() builds the chain from the parameters, as the audio thread does),
  pendingPlanGapDb; matchGain: side B = the preview gain, MATCH off while it plays; coachUndoStep = a SettingsHistory
  serial (Step::serial, undoSerial(), isDone()); finishFromWindow(). Plug-in test "Coach (the master)": preview, flip,
  back, a save during preview, keep = one UNDO step, ANALYZE AGAIN -> upToDate, a changed clip knob isn't up to date,
  top-bar UNDO -> ready, a preset load -> idle. Manual (+ Claude Docs copy): PREVIEW. (Mixology's RESUME-HERE has the
  rest.)
- Masterology 0.45.0 (2026-11-18, Sonicology Beta 33): shared RackLink / rack.js (a chain you can reorder, in Voxology and
  Mixology). Masterology keeps its order: applyRack refuses Change::order with the reason. Manual (+ Claude Docs copy):
  move a module. (Mixology's RESUME-HERE has the rest.)
- Masterology 0.45.1 (2026-11-20, Sonicology Beta 34): shared RackLink / rack.js fixes from the user's Beta 33 test;
  the Coach after APPLY compares with closeEnough (musical tolerances) instead of 2 % of a knob's range. Manual (+ Claude
  Docs copy). (Mixology's RESUME-HERE has the rest.)
- Masterology 0.46.0 (2026-11-20, Sonicology Beta 35): shared rack.js / rack.css: GUIDED MIX (its last Coach step is the
  master, through Masterology). No Masterology code changed. Manual (+ Claude Docs copy). (Mixology's RESUME-HERE has
  the rest.)

## v0.48.0 (2026-12-29): the "peaks over 0 dBTP before Masterology" note, calm and plain
- The user (Beta 51, Cubase): screenshot of the red "HEADS UP: Your mix peaks at +0.1 dBTP before Masterology ..." card:
  "what does this even mean? Why am I having to do this when I have a Mixology, Voxology, Masterology? Why wouldnt
  Masterology fix that?", then their Stereo Out (inserts Key Compass, Koolaid Man, Mixology, Masterology; meter -1.5):
  "stereo out says -1.5 how is it needing a fix?". The meter is after Masterology (the master); the note is about the
  mix before it, which only matters when exporting the unmastered mix.
- Its NEED started "Not for the master", and the Learn panel's tip() shows a plan in blue only when the answer starts
  with "No" (/^No\b/), so it showed red. Now: "GOOD TO KNOW: the mix coming into Masterology peaks at X dBTP. That's
  before Masterology: the meter on {daw:master} shows your master ..." / NEED "No. Your master is fine ..." / STEP
  Masterology off + {daw:master} fader down ceil(peak + 1) dB before exporting, put both back / STEP Mixology's "Also
  make room for Masterology" + Auto-Master again. Test: "A mix that peaks over 0 dBTP as it arrives: said calm ...".
- Not built: a one-click FIX IT (Mixology's Final Output down + Masterology compensating). Input Trim tops out at
  0 dB, so the master can't stay the same without running Auto-Master again: not worth it for a case that only
  matters when exporting the unmastered mix.
- Their Stereo Out's Pre section showed Low-Cut 150 Hz (on or off couldn't be told from the screenshot): asked them
  to check; on, it would take the bottom out of the whole song (808, kick).

## v0.49.0 (2026-12-31): one plug-in sets the vocal level
- The user's song: Stem EQ Vocals went 8.5 -> 6 -> 4 on Auto Analyze's TRY IT (takeFresh puts r.stemSuggestion in the
  fresh values) while Mixology's Auto Mix raised the vocal in the mix (Mixology hears it before the master, quiet):
  two controllers on one vocal. Also Bass +4 / Other +2 on Stem EQ (theirs). The report's "Vocals try +6.0 dB" was
  written at +8.5 (a cut) and shown at +4 (looked like a raise): chainValues has no stem ids, so moduleUnchanged("stem")
  never noticed.
- AutoMasterSettings::mixologySetsVocal (PluginProcessor: hasHandoff && MixInfo::analysed && placement thisMix ->
  AutoMasterController::setMixologySetsVocal): no vocal move; Vocals off 0 -> suggestion 0 ("down to 0 dB (from
  +4.0)"), other stems kept. Otherwise the value reads "down to / up to X dB (from Y)". Report "stemAt" (the knobs
  heard); app.js stemMovedSinceReport(): no APPLY, the Stem EQ reasons say they were for the old knobs.
- Tests: test_stemeq.cpp "Auto-Master leaves the vocal level to Mixology right before it". Plug-in files compiled
  on Linux (PluginProcessor.cpp.o, AutoMasterController.cpp.o). Manual + Claude Docs copy.
