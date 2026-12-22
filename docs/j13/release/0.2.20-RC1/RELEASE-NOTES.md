# TG Capture J13 0.2.20 RC1: release notes

Changes since J12d 0.2.19. Release candidate for review, not a production release.

## New

- **Chord capture** in Capture > Multi Sample > Chords. Each key plays a whole recorded chord from your hardware synth or a Live instrument.
- **Octave passes:** 1 to 8, ascending, descending or alternating. Every pass is recorded from the source.
- **Seven key mappings:** consecutive, white keys, octave banks, original root, custom, root range and across keys.
- **Up to three velocity layers.**
- **Progression editor** with inversions, slash bass, Drop 2 and Drop 3, locks, timing per chord, undo and redo.
- **500 progressions in 16 genres**, with search, filters, favourites, recents and your own banks.
- **Generator, voice leading and MIDI Learn** with sustain pedal.
- **Darken, Humanise and seeded Mutate.**
- **Previews** play the strum and Humanise timing exactly as they will be recorded.
- **Safe replacement:** a loaded instrument stays until every new chord is recorded and checked. Cancelling or an error keeps it.
- **Saved key layouts** with each progression, checked before use.

## Unchanged

The Notes sampler is still the default. Hardware and Ableton sampling, the Live script, Playback, Slice, Multisample, envelopes, filters, modulation, FX, Spotlight, tails, presets, folders, ION, ALLOY, plug-in identity and project format are as in J12d.

## Known faults in this candidate

1. **Capture can jump back to Multisample.** After "Keep it & capture chords", the page may return to Multisample by itself. The plug-in then still treats Capture as open, so keys may be silent. Your instrument is safe. Click Capture and choose "Keep it & capture chords" again, or click another tab to play. Seen on the Mac and reproduced on Linux.
2. **Notes can open on the wrong page.** With a bank loaded, Notes > Discard & continue may land on "Threshold & recording". Click Multi Sample, then Notes. Reproduced on Linux.

Both are timing faults in page switching. Neither loses audio or files. Fixing them needs a small source change, a review and another build.

## Limits

- Not yet tested with real hardware or in Live.
- Nobody has listened to the 500 progressions yet. 949 pairs are one chord apart and are listed for musical review. Two of the 14 extra sketches are transpositions of each other.
- Window sizes other than 100% are not confirmed on the Mac.
- Very large banks can be too big to store inside a Live Set, and the final check of a long bank freezes the editor briefly.
- Audio dropouts under 250 ms are not detected.
- The build is signed for testing and not notarised.
