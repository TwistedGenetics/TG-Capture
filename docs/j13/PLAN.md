# J13 · planner, sampler integration and review notes

Base: `b6140d67306d40321583886e5c13e9efd7e550dc` (J12d 0.2.19), through handoff `f57d2875ff56a1038798e76455380a7885e12f09`.

- **Checkpoint 1** (reviewed): the chord planner, `BankSwap`, their tests and the first version of this note.
- **Checkpoint 2** (reviewed): chord capture inside the existing sampler.
- **Checkpoint 3** (reviewed): the chord editor, generator, voice leading, MIDI Learn, starter library and octave controls.
- **Checkpoint 4** (this version): the library of 500 progressions, variation tools, user banks and the release candidate.

## What the planner does

`tg::chord::make(rows, settings)` returns either a complete plan or one located error with no keys and no takes. It uses only the C++17 standard library. The caller supplies free slots, free disk space and the audio format.

- **Rows** hold explicit pitches in strum order. Type, bass and inversion are descriptions only. The planner never sorts, folds or rebuilds a voicing.
- **Keys** hold the exact source notes, the trigger, the zone and any playback pitch. The trigger is also the zone root, which is what makes the J12d engine play it at unity.
- **Takes** run pass, then row, then ascending velocity.
- **Errors** give pass, row, note, value and a fix. Where fewer passes would solve it, `fitPasses` gives the number.
- **Mappings:** consecutive, white keys, octave banks, original root, root range with interval zones, and one chord across keys.

### Rules added after review 1

- **White keys** accept manual triggers only on white keys.
- **Octave banks** accept manual triggers only inside that pass's own 12 keys. A bank starts at the first trigger, not at the nearest C.
- **Custom** is a separate mapping mode where any free key is allowed. It needs a trigger for every pass and row, so no key is ever chosen silently. When a user switches to it, the editor should fill in the current keys.
- **Consecutive** and **original root** still accept any free key as an override. The review did not restrict them.
- **Inversion** must be from 0 to one less than the number of notes in that chord. A slash bass counts as a note, because the planner cannot tell it from a chord tone.

Chord names, inversions, voice leading and Learn are the editor's job (checkpoint 3). It always sends finished notes.

## Current paths in J12d

| Path | How it works now |
|---|---|
| Plan | `AutoPlan.h` `tg::plan` returns `Step{note, velocity, low, high, vlo, vhi}`. `note` is both the pitch sent and the zone root. |
| Start | Editor `autoRun` → `startBank`. It needs an idle Capture page and no zones or slices. |
| Discard | Going from a mapped bank to Capture shows a warning. "Discard & continue" sends `clearBank`, and `discardInstrument` clears the bank at once, **before any recording starts**. |
| Sequence | A 50 Hz message-thread timer calls `autoTick`: waiting → holding → releasing → save → gap. |
| MIDI | `startNote` and `noteOff` call `sendMessageNow` on the hardware port, or on the virtual or IAC port for Live. One `sounding` integer tracks one note. |
| Record | `rec.begin` runs under the callback lock, then the note is sent. `processBlock` fills a 60 s ring. `autoTick` copies the take and writes a 24-bit stereo WAV. |
| Live | `LiveLink.h` talks to the J12 script over local UDP. A changed `directRevision` ends the run. The script restores routes on release, on lost contact and on external changes. |
| Commit | `commitBank` re-reads every WAV, builds `zones` rows and swaps the samples in under the lock. |
| Stop | `autoEnd` sends note-off, closes the port, releases Live and resets the recorder. Closing the editor also calls it. |
| Recall | `ProjectState.h` stores one JSON model plus `SampleArchive.h` audio. Slot 0 is the main sample, slots 1–384 are zones. `InstrumentFiles.h` uses the same format for `.tgcap`. |
| Editor | `Alloy.html` `autoPanel8` builds the Multi Sample form and `livePanel10` adds the Live controls. These settings are not saved in the project today. |

Every use of the single note, all in `AutoSampler.h`: `sounding`, `startNote`, `noteOff`, the test note, recording status, WAV filename, `schedule`, `accepted`, and `root`/`low`/`high` in `commitBank`.

The table describes J12d. The Notes path still works this way.

## How chord capture works (checkpoint 2)

There is still one sampler. `startChordBank` builds a plan and fills the normal `schedule`, where each step's `note` is the *trigger*. A second list, `chordPlan`, holds the notes to send. When `chordPlan` is empty, the original Notes code runs.

| File | Role |
|---|---|
| `Source/ChordRun.h` | New. Reads and checks the request, runs one chord take, saves it, installs the bank |
| `Source/NoteQueue.h` | New. Portable. Strummed note-ons, one shared note-off, and cancellation |
| `Source/BankSwap.h` | Now used by `ChordRun.h` |
| `Source/AutoSampler.h` | Small chord branches. Opening the output and building a zone row became shared functions |
| `Source/Plugin.cpp` | Includes, teardown, a counter for instrument changes. The field-clearing part of discard became a shared function |
| `Source/Actions.h` | One line: dropping a sample on a key advances that counter |
| `CMakeLists.txt` | Three portable tests added. Version, IDs and AU target unchanged |

**One take**

1. Start recording, then wait until audio is really arriving.
2. Read the clock and the recording position together. That moment is `begin`, the only time reference for the take. The recording before it is left out of the saved file.
3. Send the notes and release them at the end of the hold, all scheduled from `begin`.
4. Ask the queue whether the chord was complete. If not, pause.
5. Wait for the exact number of tail samples, so every take has the planned length. If the audio stopped for more than 250 ms along the way, pause.
6. Write to a temporary `.part` file, read it back, then rename it to `.wav`. An unfinished file is removed. Finished WAVs are never deleted or overwritten.

**MIDI timing.** Checkpoint 1 left JUCE's MIDI thread to be checked. In JUCE 8.0.10, `MidiOutput::run()` silently drops any message more than 200 ms late, including note-offs. Chords therefore use a 1 ms `HighResolutionTimer` and our own queue. A note is marked as owned before it is sent, so it always gets a note-off. Stopping joins the timer first, then sends the note-offs. No sustain, all-notes-off or reset messages are ever sent.

**What counts as a complete chord.** Only `NoteQueue` decides this. `complete()` is true when the chord ran to its own end, every intended note was sent, every one was released, and no note-on or note-off was more than 25 ms late. The clock is read again after each message, so a port that blocks counts as late too. A chord that is cancelled or cut short is never complete. JUCE does not report whether a MIDI message arrived, so "sent" means handed to an open port. The port list is checked again at the end of each chord.

A strum may finish anywhere inside the hold. If the last note would sound for less than 25 ms, the planner adds a warning, because normal timer jitter could make those takes pause.

**What happens when something goes wrong**

| Event | Result | Loaded instrument |
|---|---|---|
| Cancel, editor closed, plug-in removed | Notes released, run ends | Unchanged |
| Live route lost | Notes released, run ends | Unchanged |
| MIDI port unplugged | Run pauses. Retry or skip reopens the port and repeats the note-offs for that chord | Unchanged |
| Late, missing or cut-short notes | Notes released, run pauses for retry or skip | Unchanged |
| Audio restarted by the host, stops arriving, or drops out | Notes released, run pauses for retry or skip | Unchanged |
| Silence or clipping | Run pauses for retry or skip | Unchanged |
| Audio device disconnects | Notes released, run ends, because the input cannot be chosen again during a run | Unchanged |
| Disk full, write error, folder missing | Run ends. Finished WAVs stay | Unchanged |
| A WAV is missing or damaged at the final check | New bank refused. WAVs stay | Unchanged |
| Another project, preset or sample is loaded | Run ends | The one just loaded wins |

**Request format.** Same fields as the Notes sampler, plus `replace` and a `chord` object with `rows` and the planner settings. Wrong types are refused, not guessed. `mapping` and `direction` are numbers in the order declared in `ChordPlan.h`.

### Differences from the checkpoint 1 proposal

- `ChordRun.h` is not a portable copy of the sequence. JUCE turned out to be readable here, so the real plug-in code is tested directly instead.
- `Actions.h` was not in the expected file list. It needs its one line so the change counter is complete.
- An unplugged MIDI port pauses the run rather than ending it, so a long capture is not lost.

## Tests in the real plug-in code

`Tests/Host` compiles the actual `Source/Plugin.cpp` against JUCE 8.0.10 on Linux. Only the outside world is replaced: MIDI ports, clock, high-resolution timer and one simple synth. It builds no AU, installs nothing, and the Mac workflow does not use it.

- `NotesTrace` prints everything observable from the Notes sampler in 14 scenarios. The output for J12d and for this branch must be identical.
- `ChordHost` runs complete banks through hardware, Live's virtual port and the IAC port, then interrupts them in every way listed above. It can hold up the clock at any chosen reading, or while any message is sent, and then checks the notes really played against the plan. The `library` section puts all 500 progressions through the real planner. The whole program takes about four minutes. Give a section name, such as `timing`, to run one part.
- `ClockHost` uses JUCE's real clock and thread, and stops at random moments.
- `RecallHost` saves projects, `.tgcap` files and samples of every kind, then opens each, plays 37 keys at two velocities through `processBlock`, and prints everything found. Files written by J12d must read identically in both versions, and J12d must still open files written by this branch.
- `EditorHost` opens the real editor window in WebKit and runs `editor.js`, which clicks, types and plays MIDI like a user. At every step it checks that nothing overlaps, leaves the window, is cut short, is smaller than 13 px or needs scrolling. It also takes the screenshots in `docs/j13/screens`. WebKitGTK is a close relative of the Mac's WKWebView, not the same thing, so fonts and menus will differ slightly.

## The chord editor (checkpoint 3)

Capture → Multi Sample has a **Notes | Chords** switch. Notes is the default and looks as it did in J12d. Chords uses the waveform's space while it is open, so everything fits in the window without scrolling. Seven views share a fixed strip with the trigger keys, preview controls and Sample all.

| View | What it does |
|---|---|
| Progression | Root, chord, inversion, slash bass, hold, tail, strum and lock for each chord. Add, duplicate, move, remove, voice lead, add colour, simplify, voicing (close, spread, Drop 2, Drop 3), undo and redo |
| Library | 500 progressions, the 14 sketches from the study, and the user's own banks. Search, seven filters, favourites, recents, shuffle within the filters |
| Generator | One chord over many roots, or chords from a scale |
| Vary | Darken, Humanise and seeded Mutate, each with a preview before it is applied |
| Learn | MIDI Learn with sustain pedal, or clicking keys. Keeps exact notes and playing order |
| Octaves & keys | Start octave, passes, interval, direction, all seven mappings, velocities, gap, recording pitch, and a key for each chord by hand |
| Source | The Notes sampler's own MIDI, audio return and Ableton controls, moved here while Chords is open |

**Who decides what.** The page only edits. `chordPlanInfo` asks the C++ planner for the key map, estimate, warnings and errors, so the screen shows what will really be recorded. There is no second planner in JavaScript.

**Previews.** A preview plays every strum exactly as it will be recorded. If the chosen beat is too short for the slowest strum in the preview, plus 100 ms to hear its last note, the beat is lengthened evenly for the whole preview. The status line gives the new length and keeps showing it after the preview ends. A preview with several chords leaves 20 ms between them.

**Loading a progression.** A saved progression includes its key layout: mapping, hand-picked keys, octave, pass, transpose, recording pitch and range settings. Velocities and gap are not part of it. In Root range and Across keys only the selected chord is sampled, so there the selection is part of the layout as well. When the layout differs from the one in use, the user chooses "Use saved keys" or "Keep current mapping". Keeping the current mapping also keeps hand-picked keys and, in those two mappings, the selected chord, all by position. Saved keys are checked twice before that choice is offered: a strict read of the file, where one wrong value refuses the whole layout, and then the C++ planner. If either fails, the reason is shown and only the chords can be loaded. Undo reverses the whole load in one step.

**Keeping the loaded instrument.** Going to Capture with an instrument loaded still asks first. There is a new choice, "Keep it & capture chords". In that state only the chord sampler is offered, because the other Capture pages would clear the instrument. "Sample all" asks before replacing.

**Saved with the project.** One `chordCapture` object, version 1, with every chord's exact notes. If saved notes and a chord name ever disagree, the notes win. Damaged or missing values fall back to defaults. Older projects have no such object and open in Notes. An older `.tgcap` keeps the current progression. MIDI and audio device choices are not stored.

**Saved on the computer.** The user's progressions are JSON files in `Chord Progressions` inside the preset folder. A progression can belong to a named bank, which is a field in its file, not a folder. Favourites and recents sit next to the existing preset-folder setting.

| File | Change |
|---|---|
| `Source/Alloy.html` | Three blocks added: styles, chord logic, chord editor. One existing line changed, for the "Keep it" choice |
| `Source/Editor.h` | Chord, learn and library messages, and three extra fields in the snapshot |
| `Source/ChordRun.h` | Plan and status for the editor, and previews of any range on the beat |
| `Source/ChordLibrary.h`, `Source/MidiLearn.h` | New |
| `Source/AutoSampler.h` | Preview steps, chords only |
| `Source/Plugin.cpp` | MIDI Learn tap, project-load counter, older-preset rule |
| `CMakeLists.txt` | One portable test added |

### Differences from the approved study

- The study stacks its sections and needs about 1,400 px. The plug-in has about 620 px, so the sections became views.
- The study's waveform drawing was only illustrative. A small live input display appears while recording instead.
- The study plays an internal synth. The plug-in plays the chosen MIDI output or Ableton track.
- MIDI Learn, slash bass, locks, strum per chord, scale chords, custom keys, favourites that persist and saved progressions are additions from the brief.

## Library and variation tools (checkpoint 4)

**Where the library lives.** `Library/progressions.txt` is the source: 500 lines written by hand as chord names, with name, moods, key and voicing style. `node Library/build.cjs` checks them and writes the rest:

| File | Use |
|---|---|
| `Source/ChordBank.txt` | What the plug-in contains. Every voicing is written out, with a stable ID |
| `Library/manifest.json` | Exact MIDI notes, tags, key, provenance and a checksum of the bank |
| `Library/REPORT.md` | Counts, rules and the closest near duplicates |
| `Library/near-duplicates.csv` | All pairs that are one chord apart |
| `Library/audition.html` | Plays all 500 in a browser and lists the ones to replace |

`Editor.h` puts the bank into the page as it is served, so the page stays one document and needs no new transport.

**What counts as a duplicate.** Two progressions are the same if they match after ignoring key, starting chord, voicing, inversion and added colour, and after joining repeated chords. The build stops on any match, including a match with a sketch. It also stops if neighbouring chords have different names but sound the same, such as Em7 and G6. The first draft broke these rules 123 times, and those entries were recomposed. `Tests/Library13.cjs` repeats the duplicate check from the MIDI notes alone, with separate code.

**Loading.** Each genre has its own hold, tail and strum, so stabs load short and pads load long. They are normal per-chord values that can be edited.

**Darken** moves chords one step down a fixed ladder on the same root: major to minor, minor 7 to half-diminished, dominant to b9 and altered. It takes the brightest one, half or all of them.

**Humanise** gives every note a delay of up to 28 ms and up to 28% less velocity. The first note stays on time and one note keeps full velocity. The values are stored with the chord, so every pass, layer, retry and preview repeats them. They travel as two optional lists, `late` and `soft`. Without them the planner and `NoteQueue` behave as before.

**Mutate** changes a chosen number of chords. Gentle changes colour and inversion, Medium adds relatives and suspensions, Wild adds tritone and third moves and swaps. It uses an integer generator, so a seed gives the same result on every computer.

All three leave locked chords alone. Darken and Mutate also leave learned chords alone, and Humanise never changes their notes. Each is one undo step.

**Existing files changed in checkpoint 4**

| File | Change |
|---|---|
| `Source/ChordPlan.h`, `Source/NoteQueue.h` | Optional delay and softness per note, with limits and errors |
| `Source/ChordRun.h` | Reads those two lists and passes them on |
| `Source/Editor.h` | Puts the library into the page |
| `Source/Alloy.html` | Library filters and banks, Vary, Drop 2 and Drop 3, four chord types, label J13 |
| `CMakeLists.txt` | Version 0.2.20 and the library file. Product IDs, AU type and install path unchanged |
| `Tests/CheckView.h` | The Mac editor test also checks that 500 progressions reach the page |

Also fixed: in Root range and Across keys, selecting another chord did not refresh the key map, so the screen could describe a different chord from the one that would be sampled.

## Corrections after RC1

See `RC2.md`.

## Risks

1. **Not yet proven on a Mac.** The Linux tests use the real sampler code with fake MIDI and audio. CoreMIDI, Live, hardware, AU validation and the editor are unverified.
2. **Port checks.** While a chord run is active, the MIDI port list is read four times a second on the message thread. This should be cheap in CoreMIDI, but needs measuring. A port unplugged and replugged within 250 ms may go unnoticed. If a synth is unplugged mid-chord and the run is then cancelled, its notes can only be stopped on the synth itself.
3. **Final check on long banks.** Reading back every WAV happens on the message thread, as J12d already does. A large bank will freeze the editor briefly.
4. **Real time exceeds the estimate.** Takes have their exact planned length, but each one adds a few timer ticks. The planner reports nominal time: 234 s for Bristol Mist.
5. **Memory.** Samples are held as stereo float. 384 takes of 6 s at 48 kHz is about 844 MiB. The old and new banks are both in memory during the swap. Very long banks can pass the host's 2 GB state limit, where J12d saves file links only.
6. **Playback transpose.** The global transpose and pitch bend still move a finished bank. It plays at unity only when they are at zero, as in J12d.
7. **Bleed.** Zero tail or zero gap is legal, so one chord's release can reach the next take. Consider a warning in the editor.
8. **Large projects.** The editor warns when a bank is too large to store inside a Live Set, but still allows it.
9. **Short audio dropouts.** A gap under 250 ms is not detected, because it cannot be told apart from normal audio buffering.
10. **Existing J12d behaviour, left alone.** In the Notes sampler, loading a project during a run is not detected, an unplugged MIDI port is not detected, and a nearly full disk may leave a short file. Fixing these would change J12d, so they need a separate decision.

## Decisions for review

1. **Trigger overrides** are one value per pass and row. The brief does not say how a row override should behave on later passes.
2. **Consecutive and original root** still allow any free key as an override. Say if these should also need custom mapping.
3. **Original root** uses the root as heard. A compensated +12 recording keeps its original key.
4. **Root range** and **across keys** take one chord and one pass, because octave passes would overlap their zones. Starting octave still works.
5. **Limits not set by the brief:** 16 notes per chord, 128 rows, pass interval 1–24 st, transpose ±48 st, recording pitch ±48 st. The last matches the engine's zone pitch limit.
6. **Skipped takes** count as resolved, as in J12d, so a bank with skips can replace a complete one. If every take is skipped, the old bank stays.
7. **Note names** use sharps, matching J12d filenames. The study shows some flats. MIDI numbers are what is stored.

8. **What a chord bank replaces.** It replaces the whole instrument: mapped zones, slices, and the main sample with its edits. The Notes sampler leaves a main sample in place. Confirmation is required if any of these is loaded.

Settled by review: a new bank never destroys the old one before it is complete and checked.

## Running the checks

```
tmp=$(mktemp -d)
cmake -S . -B "$tmp/unit" -DENGINE_ONLY=ON && cmake --build "$tmp/unit" && ctest --test-dir "$tmp/unit" --output-on-failure
node docs/j13/check.cjs
node Tests/Chord13.cjs
node Tests/Library13.cjs
python3 J12Live/test12.py
```

Plug-in tests on Linux, with JUCE 8.0.10 checked out and its usual GTK, WebKitGTK and ALSA packages installed. Five programs each compile JUCE, so allow about 20 minutes. `EditorHost` also needs Xvfb, ImageMagick and xdotool, and takes about 12 minutes to run. It starts the real Live script by itself (`Tests/Host/fake_live.py`).

```
cmake -S Tests/Host -B "$tmp/host" -DJUCE_DIR=/path/to/JUCE -DCMAKE_BUILD_TYPE=Release && cmake --build "$tmp/host"
"$tmp/host/ChordHost_artefacts/Release/ChordHost"
"$tmp/host/ClockHost_artefacts/Release/ClockHost"
WEBKIT_DISABLE_SANDBOX_THIS_IS_DANGEROUS=1 xvfb-run -a -s "-screen 0 1830x1308x24" "$tmp/host/EditorHost_artefacts/Release/EditorHost" Tests/Host/editor.js "$tmp/screens"   # the variable is only needed when running as root

mkdir "$tmp/j12d" && git archive b6140d6 Source | tar x -C "$tmp/j12d"
cmake -S Tests/Host -B "$tmp/old" -DJUCE_DIR=/path/to/JUCE -DTG_SOURCE="$tmp/j12d/Source" -DCMAKE_BUILD_TYPE=Release && cmake --build "$tmp/old"
diff <("$tmp/old/NotesTrace_artefacts/Release/NotesTrace") <("$tmp/host/NotesTrace_artefacts/Release/NotesTrace")
for from in old host; do
 export HOME="$tmp/home"; "$tmp/$from/RecallHost_artefacts/Release/RecallHost" write "$tmp/files-$from"
 diff <("$tmp/old/RecallHost_artefacts/Release/RecallHost" read "$tmp/files-$from") <("$tmp/host/RecallHost_artefacts/Release/RecallHost" read "$tmp/files-$from")
done
```

The JavaScript regression commands are listed in `.github/workflows/mac.yml`.

To roll back checkpoint 4, revert its commits. Projects saved with it still open: checkpoint 3 ignores Humanise values and Drop voicings load as their exact notes. J12d ignores all chord settings and plays finished banks as normal.
