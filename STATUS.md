# TG Capture: status

Updated 23 December 2026. **Latest checkpoint: J13 0.2.20 RC2**, `development/j13-chord-capture`.

## Now
RC2 is built and waits for ChatGPT's review and Jamie's test in Live. Not released, not installed, not in `main`.
- Reviewed source `9b49008`, built source `89550b0`, build commit `3e92013` on `build/j13-rc2-89550b0`.
- Mac run 51410325168: AU validation passed, 47 of 48 extended checks passed. The run is marked failed.
- Records: `docs/j13/RC2.md` and `docs/j13/release/0.2.20-RC2/` (results, limits, install, rollback, checklist).
## Implemented, awaiting review
- Final corrections after `9b49008`: changes by hand in Live are kept, One-shot explanation, no needless mode question, J13 RC2 in the header.
## Outstanding
- First-click menus are not proven on macOS. The simulated click never reached the page, cause not established, and seven menu checks did not run.
- Acceptance checklist in Live and with hardware: `docs/j13/release/0.2.20-RC2/ACCEPTANCE-CHECKLIST.html`.
- Musical review of the 500 progressions, including the 949 near-duplicate pairs: `Library/audition.html`.
- Other known limits: `docs/j13/release/0.2.20-RC2/TEST-RESULTS.md`.
## Restrictions in force
- No further paid Mac build without Jamie's approval. The one RC2 build is used. If a build fails, report before asking for another.
- Do not change `main`, handoff, J12 or existing build branches. No merge, release, tag, force-push or automatic install.
- Never push to `build/j13-chords-badf9ac` or `build/j13-rc2-89550b0`.
- J12d is the protected baseline. Do not remove, simplify or redesign existing functions, plug-in identity or compatibility without approval.
- Do not reduce or replace the progression library.
- Do not touch Jamie's Live Sets, MIDI ports or hardware. Never present simulated checks as proof of real MIDI or audio.
- Permanent rules: `CLAUDE.md`. Full brief: `docs/j13/CLAUDE-J13.md`. RC2 brief: `docs/tasks/J13-RC2-final.md`.
## Decided (Jamie, 23 December)
- The remembered Live instrument reconnects automatically.
- One-shot keeps ignoring loops, with an explanation. Auto Loop is not discarded.
- Mode questions appear only when something would be lost.
- The version stays 0.2.20, labelled J13 RC2.
## Accepted
- RC2 corrections at `9b49008`: accepted by ChatGPT at source-review level.
## Waiting on
- ChatGPT: review of `89550b0` and the Mac results. Jamie: checklist, and saving the J12d download before 27 December (link in the RC2 install notes).
## Next
Fix what the review or the checklist finds, then repair the Mac click test before any further build is requested.
