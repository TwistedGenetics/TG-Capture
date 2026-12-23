TG CAPTURE J13 RC2 — FINAL CORRECTIONS AND BUILD APPROVAL

ChatGPT has independently reviewed commit 9b49008.

The RC2 corrections are accepted at source-review level,
subject to the following final requirements.

OWNER DECISIONS

1. ABLETON AUTOMATIC RECONNECTION — APPROVED

Automatically reconnect the remembered Ableton instrument
when returning to Capture, reopening the editor or starting
a sampling operation.

- Validate the actual connection before sending MIDI.
- Never silently connect to an ambiguous or missing track.
- Preserve manual routing changes made in Ableton.
- Restore previous routing and monitoring safely.
- Clearly indicate connection status.
- Retain independent external hardware sampling.

2. AUTO LOOP AND ONE-SHOT — APPROVED WITH IMPROVEMENT

Retain existing One-shot playback behaviour.

When One-shot prevents looping, display a clear explanation
such as "Loop playback requires Gate mode".

Do not silently discard the user's Auto Loop setting.

3. UNNECESSARY CONFIRMATION DIALOGUES

Remove the "Switch to Capture?" confirmation when there
is no loaded sample, instrument, slice bank or unsaved
work that would be lost.

Retain all genuine destructive-operation confirmations.

4. VERSION IDENTIFICATION

Keep version 0.2.20 but clearly display J13 RC2 in both
ION and ALLOY headers so the installed candidate can
be identified immediately.

FINAL REGRESSION REQUIREMENTS

Confirm all previous corrections remain functional:

- Ableton instrument reconnection.
- First-click menu operation.
- Auto Loop ON/OFF and persistence.
- All shared controls recover after preview and recording.
- Individual velocity controls and 1–3 layer selection.
- Velocity persistence across page changes and recall.
- No unexpected switching between Capture and Multisample.
- Correct Notes and Chords page restoration.
- External MIDI and laptop keyboard operation.
- No stuck notes or unintended MIDI feedback.
- Existing J12d project and instrument compatibility.
- All 500 chord progressions and variation tools.
- Embedded and linked preset recall.
- Both skins, scaling and waveform resizing.
- All previous RC1 Mac test harness corrections.

MAC BUILD AUTHORISATION

I approve ONE Apple Silicon GitHub Actions Mac test
build of J13 RC2 once the above corrections and
available regression tests have passed.

Use a separate build branch and verify the production
source matches the reviewed development source plus
these final authorised corrections.

Do not modify main.

Run Apple AU validation and the corrected Mac editor,
project recall, sampling, routing and scaling tests.

Do not conceal failed tests behind a successful workflow.
Report every failed, skipped or incomplete check explicitly.

If the build fails, investigate and report before
requesting another paid build.

DELIVERABLES

Provide:

1. Working clickable download link for the compiled AU.
2. Complete RC2 installation package.
3. Required Ableton Remote Script, identifying whether
   the existing installed script needs updating.
4. Concise installation and rollback instructions.
5. RC1 versus RC2 change summary.
6. Prioritised Ableton acceptance checklist focused on
   Jamie's reported faults.
7. Complete automated test results.
8. Build and source commit SHAs.
9. All remaining known limitations.

Preserve the existing plugin identity and compatibility.

Do not install anything automatically, publish a
production release or merge into main.

No additional paid builds without explicit approval.

Stop when the downloadable RC2 candidate and handover
are ready for ChatGPT's independent review.

Please proceed now.
