# TG Capture J07 • AU development candidate 0.2.6

Development build for Apple Silicon. JUCE 8.0.10, AU instrument only. No Max or helper required.

Close Live, unzip the artifact and copy TG Capture.component to ~/Library/Audio/Plug-Ins/Components/ using Finder’s Go to Folder. Keep a backup of the earlier component. This development build is ad hoc signed and has no Apple notarisation.

Load TG Capture on a MIDI track. In Capture choose your audio interface and a stereo pair or mono channel. Ensure macOS permits your host to record and match the interface rate to Live. The AU input is available only when routed by the host. The source list cannot enumerate arbitrary Live tracks. Input monitoring follows the Capture page automatically. For safety select hardware again when reopening a project. Re-select after sample rate changes.

Select Arm for threshold recording or Rec for manual recording. WAVs default to Music/TG Capture. Files remain in the configured WAV folder. The saved AU state can optionally embed the main WAV and mapped audio (up to 64 MiB aggregate, prioritising the main WAV); retain original files for larger or non-embedded audio. Markers do not write files. New Take commits the selected range. Temporary drag renders should be collected in your project before closing. Enable Capture FX to hear processing on the Capture page. The input recording stays dry. Choose Sampler output to resample.

Drag the bottom-right corner to scale the editor continuously between 75% and 150%, or use the UI scale preset menu. Size is stored per instance. In Capture, external MIDI note-ons are ignored; external recording also blocks note-ons on other tabs while armed, recording or saving. Stop recording and select a sampler tab to play MIDI again. Explicit Sampler output resampling keeps MIDI playback enabled. Idle Capture audition remains available.

The main waveform defaults to a larger 250 logical pixels. Drag the resize rail below the waveform (150–600 pixels) or double-click to reset. The editor workspace scrolls to keep the lower panels available at smaller sizes. Waveform height is stored per instance. Input monitoring switches on automatically when entering external Capture and off when leaving Capture or choosing sampler-output resampling. The Monitor button still allows manual mute within a capture session to prevent double monitoring; re-entering external Capture enables monitoring again. Reopening the editor restores its last active tab and selected sub-page without automatically switching playback into Capture.

Use Playback → Loop settings and select Loop or Ping-pong, then hold a MIDI note in Gate mode. Play auditions once. Leave Laptop Keys off for Live or enable for local editor key events.

This is a development port. Selectable 4–32 voices, eight by default, up to 60 seconds of input buffering, ten filter models and four LFO shapes. EQ and dynamics share a stage, as do reverb and glitch. Prepared exports render static rack settings and simple rate conversion. They exclude performance modulation and effect tails. Time scaling changes pitch. Pitch and tempo analysis are estimates. SFZ transfer, MIDI groove export and full Max feature parity remain unfinished. Test in a disposable Live set. J06 native AU and Ableton acceptance require validation of the candidate.

GitHub Actions workflow_dispatch builds the AU. Portable tests can be run using CMake with ENGINE_ONLY=ON.


## Layout 02

The eight main tabs are Capture, Playback, Envelopes, Filters, Slice, Multisample, Modulation and FX. Presets are available in the footer. Playback contains Controls, Edit, Pitch & level, Loop and Engine. Edit opens Selection, Process, Frames and Analysis. Both skins share the same controls.

Capture displays a rolling stereo peak history while armed or recording. MAX sets start and MIN sets stop. The full drag handle uses the original file. The other handle renders the selected edit. A recovered embedded source is written as a temporary WAV for full drag.

Slice supports double-click to divide, drag to move, right-click or Delete to merge into the previous slice, and Undo marker. Shift-drag selects a range. The first marker is fixed. A marker needs at least four frames on each side.

Multisample accepts one WAV per drop on the keyboard. For imported bytes the limit is 64 MiB per drop. Drop on an occupied key to inherit its range and root. Map selection adds the highlighted audio instead. Key limits and root changes are shared across a matching range. Velocity limits are per layer. Split velocity divides 1–127 evenly. Stack all restores the full range. There are 16 sample slots overall and up to three simultaneous layers per note. Layers share the existing voice budget. Use poly mode and at least four voices for a three-layer instrument. Mono plays the first match. Back up older sessions with overlapping zones before opening them, since all matching layers can now sound.

## Verification

The J07 checklist covers host acceptance. macOS compilation, auval and Live checks are pending. For a manual GitHub Actions build, select the J07 branch in the TG Capture Mac workflow. The pinned J06a workflow on main builds the older version.
