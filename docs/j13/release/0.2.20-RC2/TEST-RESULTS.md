# TG Capture J13 0.2.20 RC2: test results

| | |
|---|---|
| Reviewed source | `9b49008bf340efa9699dec1aca6d9d54ef288ab4` |
| Source of this build | `89550b0bf0bdad88ba59f21e72055b83a467765a`: the reviewed source plus the authorised corrections, all in `Source/Alloy.html` |
| Build commit | `3e92013ac6cbea25c45788b6009c3db11ae5401f`, one commit later. Only the workflow differs, and the run checked that |
| Mac run | https://github.com/TwistedGenetics/TG-Capture/actions/runs/51410325168, the only RC2 run |
| Machine | GitHub macOS 15.8.3, Apple Silicon, Xcode 16.4 |
| AU package | artifact 17695691597, sha256 `6be96a4055db58b0ce79eefe325646d9be79311b251fcb1a7af77d86264c1d9a` |
| AU binary | sha256 `4f6cabcd10c97970c1534e1bdfb000e1d682b9b8a8388f78b22c34f78f7bde9b` |

**The run is marked failed because of one check, listed first.** The AU was built, validated and stored before that check ran.

## Failed and incomplete on the Mac

| Check | Result |
|---|---|
| A simulated mouse click reaches a checkbox | **Failed.** The test program's click had no effect on the page |
| Five menus each open with one native click; first click after a menu; nothing held afterwards | **Did not run**, because they depend on that click |

The cause is not established. The likely one is the test program: it runs as a background tool, and its window may not accept clicks. This was the first time the test sent real mouse events on a Mac, so there is no earlier result to compare with. The same page passes real clicks and native menus on Linux. **First-click menus on macOS are therefore not proven. Section 2 of the acceptance checklist covers them.**

## A. Passed on the Mac, in the real AU

| Check | Result |
|---|---|
| Source comparison with the reviewed commit | Only `Source/Alloy.html` differs |
| Engine tests | 15 of 15 |
| JavaScript, library and Live script tests | Pass |
| Identity aumu TgCj TwGe, arm64, version 0.2.20 | Pass |
| Apple AU validation | Pass |
| Editor opened and closed twice, all tabs, both skins, WAV drops, state round trip | Pass |
| Extended test | 47 passed, 1 failed |
| of which: J12d projects with a take, slices and a mapped instrument recall and play | Pass. The three RC1 reader failures are gone |
| of which: chord preview, 12-take chord bank, playing it, cancelling a replacement | Pass, no notes left sounding |
| of which: Notes sampler, 2 velocity layers typed into the dials | Pass |
| of which: Source controls and Auto Loop after a preview | Pass |
| of which: RC2 header, One-shot explanation, no needless question, question kept with an instrument loaded | Pass |
| of which: Live route, using the real script with a pretend Set and the AU's own virtual MIDI port: connect, test note, leave and return, sample, restore, change by hand, missing track, back to hardware | Pass, no notes left sounding |
| of which: seven chord views in both skins at 75, 100 and 125% | Pass. The four RC1 size failures are gone |

## B. Passed on Linux, with the real plug-in source

MIDI ports, clock, audio input and synth are simulated. The mouse, keyboard and native menus are real.

| Check | Result |
|---|---|
| Editor window | 3,496 checks, including every menu on every page in both skins at 75, 100 and 150% |
| Chord capture, cancellation, unplugging, full disk, lost Live route, Auto Loop | 3,373,017 checks |
| Notes sampler against J12d | Identical, 351 lines |
| Project and instrument recall against J12d, embedded and linked, both directions | Identical, 498 lines each way |
| Chord logic, including Darken, Humanise and Mutate | 75,037 checks |
| Library | 8,600 checks, 500 progressions in 16 genres |
| Live routing logic, focus and laptop keys, waveform resizing, presets, slices, dialogues | Pass |
| Real clock | 400 random stops |
| Memory checks on Auto Loop, saving, audio, library, hardware and Live port | No errors. The timing, disk and thread sections were not repeated, because no native code changed after the review |

## C. Not tested. Needs Jamie's Mac

Ableton Live itself, real MIDI hardware, an audio interface, a MIDI keyboard with a pedal, first-click menus on macOS, 150% on the Mac, waveform resizing by hand, and how anything sounds.

## Known limits

- First-click menus on macOS are not proven, see above.
- Opening a project with Capture showing reconnects the saved Live instrument and changes that track's routing until Capture is left. Leave Capture before saving a Set.
- Auto Loop is heard in Gate mode only, as in J12d.
- A number still being typed when the window closes is not saved.
- Nobody has listened to the 500 progressions yet. 949 pairs are one chord apart and wait for musical review.
- Very large banks can be too big to store inside a Live Set, and the final check of a long bank freezes the editor briefly.
- Audio dropouts under 250 ms are not detected.
- Signed for testing, not notarised.
