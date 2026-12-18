TWISTED GENETICS   /   TG CAPTURE   /   JUCE J01
First native source build. Keep your Max I3 projects and sample files intact.

START ON MAC
Extract the entire project into a writable folder. Close music projects before
building. Requires Xcode command line tools, CMake 3.22+ and internet on the
first build for JUCE 8.0.10. Open Build Mac.command in Finder. It opens a
Terminal window for the build. No sudo and no automatic plug-in installation.
If macOS blocks downloaded scripts, inspect the code and use your normal
approved developer workflow. The equivalent commands are inside the script.
The output folder opens only on success. Mac-build.log contains the build log.
This source package contains no prebuilt, signed or notarised Mac application.

1. Open Standalone/TG Capture.app first. Open Examples/01_Source.wav.
2. Gate and Forward loop. Move L END to 75% (1.50 s). Hold C3 for three
   seconds. The four middle notes repeat. Toggle Release in loop to Play
   through for the ending. Compare Examples/02_Forward_through.wav.
3. Ping-pong, Release in loop, Release 1000 ms. Repeat and compare 03.
   Play once always auditions from S to E. Panic stops playback.
4. Select hardware input and MIDI in the standalone settings. If standalone
   input is muted for feedback protection use headphones before enabling it.
   Monitor is off by default. Test Record / Stop rec then Arm at -24 dB,
   Stop at -48 dB. Automatic recording stops after 500 ms of quiet.
   150 ms pre-roll. Up to 60 seconds per take. Last 5 s saves recent input.
   New 24-bit stereo WAVs go to ~/Music/TG Capture JUCE. Audio input is
   buffered in RAM while active, even when unarmed. Monitor is -12 dB.
   Normalise scales playback to a peak of -0.3 dBFS before output gain.
   It never overwrites the source. Keep levels moderate with chords.
5. For Live, quit Live and copy VST3/TG Capture.vst3 to
   ~/Library/Audio/Plug-Ins/VST3/ or AU/TG Capture.component to
   ~/Library/Audio/Plug-Ins/Components/. Open Live and rescan if needed.
   Use a fresh MIDI track. Use Live's computer keyboard or a MIDI controller.
   J01 requests a stereo input. Live may not expose it for an instrument.
   Test the input meter first. There is no direct hardware selector inside
   the plug-in. Test recording in standalone if the host offers no input.
6. Save and reopen a new test Set. Source recall is by absolute path.
   Keep files in place. Test delete/undo separately. Max sets do not convert.

SCOPE
One native eight-voice playback path, cubic resampling, ADSR, loop modes,
stereo low-pass with sine LFO, waveform drop and draggable boundaries,
capture and level display. Filters and modulation here are initial versions.
No Max, Node, JWeb or external keyboard helper required.
Outstanding work includes the full filter/FX rack, routing, independent
modulation sources, custom folders/history, fades and loop crossfade,
zoom and editing tools, outgoing WAV dragging, slices, multisampling,
presets, skins, plug-in automation and exact ALLOY layout parity.
The UI is resizable. J01 doesn't host an additional detached editor.
The first version copies captured audio under the processor lock at stop.
Check for glitches on long takes. Disk failures do not have retry yet.
Do not rely on this prototype for irreplaceable recordings.

VALIDATION
Tests/Engine.cpp checks the portable engine at three sample rates. Tests/Render.cpp
produces the provided mono examples directly from that same engine.
CMake -DENGINE_ONLY=ON builds the tests without JUCE. The developer environment
compiled Source/Plugin.cpp against JUCE headers on Linux. No Mac link, host
validation, runtime UI check or CPU benchmark has been performed.
Check JUCE licence requirements before redistribution.
