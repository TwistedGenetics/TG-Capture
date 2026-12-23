# TG Capture J13 · 0.2.20 · release candidate

Status: **RC1 built, not released.** The build, its test results, known faults, install and rollback steps and the acceptance checklist are in `0.2.20-RC1`. **RC2 is source only and waits for review.** It fixes the known faults of RC1 and the faults Jamie reported. See `../RC2.md`.

## What is new since J12d 0.2.19

- Chord capture in Capture → Multi Sample: each key plays a whole recorded chord. Up to 8 octave passes, 7 key mappings and 3 velocity layers.
- A chord editor, generator, voice leading and MIDI Learn.
- A library of 500 progressions in 16 genres, with search, filters, favourites and your own banks.
- Darken, Humanise and seeded Mutate.
- A loaded instrument stays until every new chord is recorded and checked.

The Notes sampler is still the default. Its MIDI, recording and saving are identical to J12d in the comparison tests.

## Before release

Each step needs Jamie's approval.

1. **Review** of this branch.
2. **Listen** to the library with `Library/audition.html`. Send the list of IDs to replace.
3. **Mac test build.** Create a build branch from the approved commit and use `mac-j13.yml.proposed` with that branch name and SHA. One run on a macOS runner takes about 3 minutes, going by J12d. It builds the AU, runs Apple's validation and opens the editor twice. It does not touch `main` or any installed plug-in.
4. **Back up** the installed `TG Capture.component`, then test the new one in a copy of a Live Set.

## Checks that need the Mac

- [ ] AU validation passes and the editor opens twice
- [ ] The editor fits at 75, 100, 125 and 150% in both skins. Menus and fonts look right in WebKit on macOS
- [ ] An existing J12d Set recalls: single take, slices, mapped instrument, embedded and linked
- [ ] Notes sampling with hardware works as before
- [ ] Bristol Mist with hardware: 12 keys, 36 takes, no hanging notes, no late-note pauses
- [ ] Unplug the MIDI interface during a run, reconnect it, then Retry
- [ ] Ableton Instrument route: capture a bank, then confirm that the source track's routing is restored
- [ ] Cancel a run with an instrument loaded: the old instrument still plays
- [ ] MIDI Learn from a real keyboard with a sustain pedal
- [ ] Humanise sounds the same in the preview and in the recorded take

Added for RC2:

- [ ] Every menu opens on the first click, also straight after typing a value and after working in Live
- [ ] A menu left without choosing gives the computer keyboard back to Live
- [ ] Live instrument: leave Capture, return, and play a test note. Then sample, cancel and sample again
- [ ] Reopen the Set with Capture showing: the instrument reconnects, and saving the Set does not keep the temporary routing by surprise
- [ ] Auto Loop on, sample two velocity layers, hold and release a key

## Going back to J12d

Quit Live, restore the backed-up component and rescan. Projects saved with J13 open in J12d: finished chord banks play as normal mapped instruments, and the chord settings are ignored. The Live script is unchanged.
