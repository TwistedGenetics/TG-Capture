# TG Capture J13 0.2.20 RC1: test results

| | |
|---|---|
| Reviewed source | `badf9ac3b51ed5343bb9fad60b8ae4319a741176` |
| Build commit | `0a9d51579ba9f4a7b81ae7d1987208e0da2d86ca`, one commit later. Only the workflow and tests differ, and the run checked that |
| Mac run | https://github.com/TwistedGenetics/TG-Capture/actions/runs/51172897253, the only J13 run |
| Machine | GitHub macOS 15.8.3, Apple Silicon, Xcode 16.4 |
| AU package | artifact 17595958663, sha256 `346795ee67fb473e308a18e709d1d7a1a19aae451ee816a14c79d6fe0245ad1f` |
| AU binary | sha256 `d6cd3c42aacc950b95121c94f44bc2cf4d6fdbf1114955ece60bc4aac633daf1` |

## A. Automated, in the real AU on the Mac

| Check | Result |
|---|---|
| Source identical to the reviewed commit | Pass |
| Engine tests | 15 of 15 |
| JavaScript, library and Live script tests | Pass |
| Identity aumu TgCj TwGe, arm64, version 0.2.20 | Pass |
| Apple AU validation | Pass |
| Editor opened and closed twice, both skins, all tabs, WAV drops | Pass |
| State round trip between two instances | Pass |
| J12d projects: take, slices, mapped | Play correctly: 37, 3 and 2 keys sound, the same as in J12d. Silent after note-off |
| Chord preview through macOS MIDI | Pass: exact notes in order, all released |
| Chord bank through macOS MIDI and the AU input, with a simulated synth | Pass: 12 takes, 12 zones, 51 note-ons, none left sounding |
| Playing the finished bank | Pass: sounds, then silent after note-off |
| Seven chord views in both skins at 100% | Pass: nothing cut off or overlapping |

### The eight extra checks that failed

These ran after the AU had passed validation and been stored.

| Failed | Cause |
|---|---|
| 3 × "J12d project recalled" | Test mistake. It could not read the project file header, so it counted 0 zones. The play test shows that the projects loaded |
| 1 × "Sample all" unavailable | **Plug-in fault 1** in the release notes. The same failure was reproduced on Linux with a late status update |
| 4 × window at 75% and 125% | The test window did not change the page size, so those sizes are **not confirmed** on the Mac |

Because of the "Sample all" failure, these did not run on the Mac: cancelling a replacement, and a Notes sampler bank through macOS MIDI. Both pass on Linux.

## B. Automated on Linux, using the real plug-in source

MIDI ports, clock, audio input and synth are simulated.

| Check | Result |
|---|---|
| Notes sampler against J12d | Identical, 351 lines |
| Project and instrument recall against J12d, both directions | Identical, 498 lines each way |
| Chord capture, cancellation, unplugging, full disk, lost Live route | 3,366,267 checks passed |
| Editor window, both skins, four sizes | 869 checks passed |
| Chord logic | 75,015 checks passed |
| Library | 8,600 checks passed |
| Real clock | 400 random stops passed |
| Memory checks | No errors |
| Mac editor test, replayed before the build | Every step passed, both openings |

## C. Not tested. Needs Jamie's Mac

Real hardware, a real audio interface, Ableton Live and its routing, a MIDI keyboard with a pedal, window sizes other than 100%, and how anything sounds. See the acceptance checklist.
