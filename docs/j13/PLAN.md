# J13 checkpoint 1 · planner and integration note

Base: `b6140d67306d40321583886e5c13e9efd7e550dc` (J12d 0.2.19), through handoff `f57d2875ff56a1038798e76455380a7885e12f09`.

Checkpoint 1 adds five files: `Source/ChordPlan.h`, `Source/BankSwap.h`, a test for each, and this note. Nothing in the plug-in includes them. No runtime, build or workflow file has changed, so J12d behaves exactly as before.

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

The chord generator, voice leading, Learn, filenames and timed MIDI events are not part of this checkpoint.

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

## Proposed integration for checkpoint 2

**Keep one sampler and add a parallel list of chord sends.** For a chord bank, each take still becomes a normal `tg::Step`, with `note` set to the *trigger*. `schedule`, `accepted`, zone mapping, retry, skip and pause then keep working as they do now. A second immutable list holds what to send for each take. If that list is empty, the original Notes code runs.

Only these points need a chord branch:

1. `startBank`: build the chord plan, check free space, show the planner's error, and allow a confirmed replacement.
2. Note on and off: use the new note queue instead of `sounding`.
3. Hold, tail and watchdog: read them from the row instead of `recipe`.
4. Status and filename: progression, pass, chord, trigger and velocity.
5. `commitBank`: install through `BankSwap`, write `pitch` when compensation is on, and base the auto-loop end on the row's hold and tail.

**Note queue (`Source/NoteQueue.h`).** Portable and tested with a fake port and clock. It has a fixed 16-note table for one port and channel, produces strummed note-ons and a common note-off, and cancels by dropping unsent notes, then releasing only the notes it sent.

**Strum timing.** The 50 Hz timer cannot time an 8 ms strum. The preferred route is JUCE's `MidiOutput` background thread. The cancel order must be: stop and join the thread, clear pending messages, then send note-offs for every note that may have been sent. Two points need checking against the pinned JUCE 8.0.10 source, which I could not download here: whether late messages are dropped, and whether the virtual port behaves the same way. If either is a problem, use a high-resolution timer that owns the queue.

**Capture before note-on.** J12d arms the recorder and then sends the note straight away, so the note can leave before the first audio block is recorded. The chord path should wait until `rec.length > 0` before its first note-on. The Notes path stays as it is.

**Replacing a bank.** Chord capture must not use J12d's discard-first route. `Source/BankSwap.h` holds the replacement logic:

1. Starting over a loaded instrument needs explicit confirmation.
2. The old instrument stays loaded while takes are written to new files. The chord path reports each finished take to `BankSwap`.
3. Cancel, recording failure, disk error, lost route and teardown only drop the list of new takes. The old instrument is not touched, and no WAV is deleted.
4. When every take is recorded or explicitly skipped, each WAV is read back. Its length, rate, channels and content are checked.
5. The new samples and mapping are built separately. Running out of memory here also leaves the old instrument alone.
6. One swap under the audio lock installs the new bank. The old one is freed after the lock is released.
7. If a project or preset was recalled during the run, the swap is refused, so the recalled instrument wins.

The wiring needs a counter that changes whenever the instrument changes. The existing `revision` is not enough, because dropping or relinking a mapped sample does not change it. The swap must cover everything J12d's discard clears: main sample, slices, edits, zones and the model fields that go with them. The new model values should be prepared before taking the lock.

The Notes path keeps its current behaviour, since J12d must not change. The editor route into chord capture that skips `clearBank` belongs in checkpoint 3. Until it exists, a user cannot reach this path with a bank loaded.

**State.** Add one versioned `chordCapture` object to the model. Older projects do not have it and open in Notes. Device names stay out of it. This is only wired up in checkpoint 3.

### Files expected in checkpoint 2

| File | Change |
|---|---|
| `Source/NoteQueue.h`, `Tests/NoteQueue.cpp` | New |
| `Source/ChordRun.h`, `Tests/ChordRun.cpp` | New. Portable take sequence and mapping, tested with a mock port, recorder and disk |
| `Source/AutoSampler.h` | The five chord branches above |
| `Source/BankSwap.h` | Only if the wiring shows a need |
| `Source/Plugin.cpp` | Includes, the instrument change counter, and flushing owned notes on teardown |
| `CMakeLists.txt` | Add portable tests only. Version, IDs and AU target unchanged |

Editor files, `Alloy.html`, `ProjectState.h`, `SampleArchive.h`, `J12Live` and workflows should not change in checkpoint 2.

## Risks

1. **Stuck notes.** A chord multiplies the cost of a missed note-off. The cancel race above needs the most careful review.
2. **Disconnected hardware.** J12d does not detect a MIDI port that disappears. The note-offs cannot arrive, and the run ends only through silence or timeout.
3. **Disk full.** J12d checks the WAV write result but not the final flush. A nearly full disk could leave a short file counted as good. `BankSwap` catches this for chord takes by checking each file's length before the swap.
4. **Real time and size exceed the estimate.** Phases advance on timer ticks, so each take runs slightly long. The planner reports nominal figures: 234 s for Bristol Mist. The free-space check needs a margin.
5. **Memory.** Samples are held as stereo float. 384 takes of 6 s at 48 kHz is about 844 MiB. Very long banks can pass the host's 2 GB state limit, where J12d falls back to saving file links only. `memoryBytes` is there so the editor can warn first. While a replacement is being built, the old and new banks are both in memory.
6. **Playback transpose.** The global transpose and pitch bend still move a finished bank. It plays at unity only when they are at zero, as in J12d.
7. **Bleed.** Zero tail or zero gap is legal, so one chord's release can reach the next take. Consider a warning in the editor.
8. **`AutoSampler.h` needs JUCE.** Its edits cannot be compiled or run in this Linux setup. The portable tests cover the logic, not the wiring. The wiring stays unproven until an approved Mac build.

## Decisions for review

1. **Trigger overrides** are one value per pass and row. The brief does not say how a row override should behave on later passes.
2. **Consecutive and original root** still allow any free key as an override. Say if these should also need custom mapping.
3. **Original root** uses the root as heard. A compensated +12 recording keeps its original key.
4. **Root range** and **across keys** take one chord and one pass, because octave passes would overlap their zones. Starting octave still works.
5. **Limits not set by the brief:** 16 notes per chord, 128 rows, pass interval 1–24 st, transpose ±48 st, recording pitch ±48 st. The last matches the engine's zone pitch limit.
6. **Skipped takes** count as resolved, as in J12d, so a bank with skips can replace a complete one. If every take is skipped, the old bank stays.
7. **Note names** use sharps, matching J12d filenames. The study shows some flats. MIDI numbers are what is stored.

Settled by review 1: a new bank never destroys the old one before it is complete and checked.

## Running the checks

```
tmp=$(mktemp -d)
c++ -std=c++17 -O2 Tests/ChordPlan.cpp -o "$tmp/ChordPlanTests" && "$tmp/ChordPlanTests"
c++ -std=c++17 -O2 Tests/BankSwap.cpp -o "$tmp/BankSwapTests" && "$tmp/BankSwapTests"
cmake -S . -B "$tmp/unit" -DENGINE_ONLY=ON && cmake --build "$tmp/unit" && ctest --test-dir "$tmp/unit" --output-on-failure
node docs/j13/check.cjs
python3 J12Live/test12.py
```

The JavaScript regression commands are listed in `.github/workflows/mac.yml`.

To roll back, delete the five new files. Nothing depends on them.
