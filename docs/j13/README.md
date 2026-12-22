# J13 · Chord Capture and Harmony Library

[Claude implementation brief](CLAUDE-J13.md) · [Downloadable interactive ION study](TG-Capture-J13-ION.html) · [Planner checks](check.cjs)

Download the HTML using GitHub’s Download raw file button. Open the saved file in Safari or Chrome. It runs offline and makes no requests. Keep the output low when auditioning.

1. Play Bristol Mist. The four chord shapes repeat at +12 and +24. Each trigger advances just one semitone.
2. Try a different inversion, Voice lead, Spread, or the expandable chord generator and on-screen Learn keyboard. Undo restores a previous chord edit. Search by style or chord and star favourites for the session.
3. Compare Consecutive, White keys and Octave banks. Press Sample All, then play the cyan keys or press A W S E D F T G Y H U J K. Change velocity to switch layers. Click Capture to edit again.
4. Try eight passes to check the out-of-range message. Escape stops the preview. Cancelling a render keeps the previous complete bank.

The mock-up uses a browser synth and accelerated mono rendering. The size estimate assumes 44.1 kHz stereo 24-bit WAV. The preview plays one bar per chord, while rendering uses hold and tail. The graph before audition is illustrative. Browser audio and memory are temporary. The 128 MiB preview guard and 16-row editor are demo limits. No live MIDI, device routing, AU installation, WAV export or disk writes. The 14 sketches illustrate the library, including the original Bristol Mist example. The target library, additional mapping modes and advanced variations are specified in the brief.

Run `node docs/j13/check.cjs` from the repository root. This checks the demo script syntax and planner only. It cannot certify the native plug-in or audition quality.

The parent is the exact J12d Apple Silicon build [b6140d6](https://github.com/TwistedGenetics/TG-Capture/commit/b6140d67306d40321583886e5c13e9efd7e550dc) from [run 50690527235](https://github.com/TwistedGenetics/TG-Capture/actions/runs/50690527235). This branch contains documentation and prototype files only as changes. No new build is authorised.
