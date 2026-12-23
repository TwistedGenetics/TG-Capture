# J13 0.2.20 RC2 · corrections for review

Reviewed at `9b49008`. The authorised final corrections below came after that review. Base: RC1 (`0a9d515`, source `badf9ac`). The library, planner, sampler engine, Live script, workflows and `main` are unchanged.

## What was wrong, and what changed

| Report | Cause in RC1 | RC2 |
|---|---|---|
| Capture jumps back to Multisample; Notes opens the wrong page | A status update that was already on its way arrived after the click and overwrote the page with older values | Every change the page sends has a number (`pageStamp`). Updates that are older than the last change cannot undo it |
| Found while testing: a page change made while a test note or preview is ending never reaches the plug-in. The screen shows the new page, but keys stay silent and a Live route is kept | The plug-in ignores changes while notes play | The page sends it again as soon as the notes are over |
| Menus need several clicks | Leaving a number field rebuilt the whole panel between mouse-down and menu, so the click hit a control that no longer existed | The panel is brought up to date in place (`patch13`). Nothing under the mouse, open or being typed in is replaced; the change waits until the interaction is over (`installHand13`) |
| First click on a dial or piano key ignored after using a menu | The menu swallows the mouse-up. WebKit then reports the next press as a movement | The missing press is restored from the mouse-down. Lost mouse-ups, cancelled pointers, window switches and dragging off a control all recover |
| Auto Loop cannot be enabled; other Source controls dead | While chords play or record, the editor disabled everything in Source. The shared controls are never rebuilt, so they stayed disabled until the editor was reopened: MIDI OUT, Channel, Refresh, Audio return, Normalise, Trim, Auto Loop, Velocities, Bank, the ranges and times, Test note, and Start, Pause, Retry, Skip and Cancel | One function owns the lock (`lockShared13`) and derives it from the present state every time. The lock while chords play or record is kept |
| Velocities forgotten | Notes settings were never saved. Chord settings were saved 150 ms late and not at all if a run started first | Saved at once with the project |
| Live instrument selected but silent | The script gives the route back when Capture is left or a run ends. The page went on showing the selection as if it were connected | Selection and connection are separate. See below |

**Did the disabled controls explain the earlier velocity and menu reports?** Partly. They explain a velocity field, menu or button that stays dead after a preview with Source open. The extra clicks and the lost values had the separate causes above.

## New behaviour

- **Velocity layers:** a menu for 1, 2 or 3 and one dial for each layer, in ION and ALLOY. Drag, or double-click the dial or number to type. Values must rise, so a value stops next to its neighbour. Each layer count keeps its own values. Notes and Chords have separate settings. Takes and duration follow at once.
- **Auto Loop:** an illuminated ON/OFF switch. Shared by Notes and Chords, as before.
- **Live route:** the instrument is remembered by track name. The route is made again on returning to Capture, on reopening the editor there, and before a test note, preview or run. The note or run starts only when the script has confirmed the route. The status says *Connected*, *Connecting*, *Ready* (connects when needed) or *Not connected* with the reason.
- **Restore** means leave it alone, also after reopening, until you press Apply, choose an instrument, play or sample. A routing change made by hand in Live is not fought.
- **After a run** the source track still gets its own routing back, as in J12d. The status then says *Ready*.
- **All Notes Off** goes to the virtual MIDI port before a route is given back. The IAC port is not covered; the sampler's own note-offs are sent there as before.
- **Hardware** port, channel and Notes settings are saved with the project. A missing port is shown by name as not connected. The audio device is remembered while the editor is open, but a project never opens an audio device by itself.
- Saving or opening an instrument or preset does not change the sampler setup. Older projects without a saved setup keep the current one.

## Final corrections after review

Jamie's decisions, all in `Source/Alloy.html`. No native code, library or Live script changed after `9b49008`.

1. **Automatic Live reconnection is approved** on return to Capture, on reopening the editor and before sampling. New: a routing change made by hand in Live now also stays after leaving Capture, returning or reopening. It connects again on Play, sample or Apply. If Live could not put something back ("Check original ... manually"), the status says so and nothing more is changed until the user acts.
2. **One-shot** still ignores loops, as in J12d. Where a loop is set, "Loop playback requires Gate mode" appears beside Auto Loop, in the zone editor and in Playback's loop settings. The loop settings are kept.
3. **"Switch to ...?"** appears only when a take, instrument, slices, edits, undo history or running work would be lost. This applies to Capture, Playback, Slice and Multisample.
4. **The header shows J13 RC2** in ION and ALLOY. The version stays 0.2.20.

## Tests

All on Linux, with the real plug-in code and the real editor page.

| Test | Result |
|---|---|
| `EditorHost`: the real editor in a browser window | 3,496 checks |
| of which: every menu on every page, both skins, 75, 100 and 150%, one real mouse click each, with a status update while it is open | 454 menus |
| of which: velocity in Notes and Chords, typing then clicking elsewhere, dragging during status updates, 1, 2 and 3 layer sampling | pass |
| of which: shared controls after preview, stop, finished run, cancel, silent take, lost MIDI output and failed start | pass |
| of which: late status updates after every page choice, 6 rounds, and 40 rapid page changes | pass |
| of which: real Live script with a pretend Set: leaving, returning, reopening, recall, runs, cancel, busy Live, renamed track, changed by hand, restarted Live, second plug-in, Restore, hardware switching, no stuck notes | pass |
| `ChordHost`, with a new section for Auto Loop | 3,373,017 checks |
| of which Auto Loop: Notes and Chords, on and off, Trim on and off, 1 to 3 layers. Every zone has its loop and braces, holds for 2 s from a 0.3 s sample, stays between the braces, stops after note-off, and survives project recall | 6,744 checks |
| `NotesTrace` against J12d: Notes MIDI, recording and saving | identical, 351 lines |
| `RecallHost` against J12d, projects opened both ways | identical, 498 lines, twice. The RC2 projects include the new saved settings |
| Engine unit tests, page logic, library, clock, Live script | pass |
| `mac13.js`, the page half of the Mac test, run on Linux | 37 passed, 0 failed, 1 skipped (native Mac menus) |

**Proof that the tests catch the faults.** The same script was run on RC1's page: typing a value and then clicking a menu failed, and after one preview Auto Loop, Trim, Normalise, MIDI OUT, Channel and Test note were all disabled. With RC2 both pass. The page-change test fails when its fix is taken out.

**Mac harness.** The project reader now understands the TGSP header, which caused 3 false failures. The window sizes now go through the plug-in's own resize, which caused 4. A script that stops early now counts as a failure.

## Limits

- Not tested in Live or with hardware. For the Mac results see `release/0.2.20-RC2/TEST-RESULTS.md`. The Linux menu tests use WebKitGTK and its native menus. macOS menus differ in detail, so this needs one check by hand.
- The Live tests run the real Remote Script over its real socket, but the Set is a pretend one.
- A number that is still being typed when the plug-in window is closed is not saved.
