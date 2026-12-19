# TG Capture J05

Development build for Apple Silicon. JUCE 8.0.10, AU instrument only. No Max or helper required.

Close Live, unzip the artifact and copy TG Capture.component to ~/Library/Audio/Plug-Ins/Components/ using Finder’s Go to Folder. Keep a backup of the earlier component. This development build is ad hoc signed and has no Apple notarisation.

Load TG Capture on a MIDI track. In Capture choose your audio interface and a stereo pair or mono channel. Ensure macOS permits your host to record and match the interface rate to Live. The AU input is available only when routed by the host. The source list cannot enumerate arbitrary Live tracks. Input monitoring follows the Capture page automatically. For safety select hardware again when reopening a project. Re-select after sample rate changes.

Select Arm for threshold recording or Rec for manual recording. WAVs default to Music/TG Capture. Files stay external so keep them with the session. Markers do not write files. New Take commits the selected range. Temporary drag renders should be collected in your project before closing. Enable Capture FX to hear processing on the Capture page. The input recording stays dry. Choose Sampler output to resample.

Drag the bottom-right corner to scale the editor continuously between 75% and 150%, or use the UI scale preset menu. Size is stored per instance. In Capture, external MIDI note-ons are ignored; external recording also blocks note-ons on other tabs while armed, recording or saving. Stop recording and select a sampler tab to play MIDI again. Explicit Sampler output resampling keeps MIDI playback enabled. Idle Capture audition remains available.

The main waveform defaults to a larger 250 logical pixels. Drag the resize rail below the waveform (150–600 pixels) or double-click to reset. The editor workspace scrolls to keep the lower panels available at smaller sizes. Waveform height is stored per instance. Input monitoring switches on automatically when entering external Capture and off when leaving Capture or choosing sampler-output resampling. The Monitor button still allows manual mute within a capture session to prevent double monitoring; re-entering external Capture enables monitoring again. Reopening the editor restores its last active tab and selected sub-page without automatically switching playback into Capture.

Use Playback → Loop settings and select Loop or Ping-pong, then hold a MIDI note in Gate mode. Play auditions once. Leave Laptop Keys off for Live or enable for local editor key events.

This is a development port. Eight voices, up to 60 seconds of input buffering, ten filter models and four LFO shapes. EQ and dynamics share a stage, as do reverb and glitch. Prepared exports render static rack settings and simple rate conversion. They exclude performance modulation and effect tails. Time scaling changes pitch. Pitch and tempo analysis are estimates. SFZ transfer, MIDI groove export and full Max feature parity remain unfinished. Test in a disposable Live set. No claim of host validation.

GitHub Actions workflow_dispatch builds the AU. Portable tests can be run using CMake with ENGINE_ONLY=ON.
