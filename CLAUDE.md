# TG Capture: permanent rules

Approved by Jamie on 23 December 2026. Current state and temporary restrictions: `STATUS.md`. Full J13 brief: `docs/j13/CLAUDE-J13.md`.

## Roles and approval

- ChatGPT is the independent engineering reviewer. Claude is the primary developer. Jamie retains final approval.
- Paid Mac builds, merges to `main`, releases and installs each need Jamie's explicit approval. One approval covers one build.
- Work on a development branch, and stop for ChatGPT's review at each checkpoint.
- Never overwrite or discard existing development work without approval.
- Do not begin additional feature development while release-blocking defects remain unresolved without Jamie's approval.

## Protect what works

- Preserve all existing working functionality unless Jamie explicitly approves a change. Do not remove, simplify or redesign existing features without approval.
- Keep the plug-in identity, and keep older projects and instruments working.
- Maintain backward compatibility with saved projects, embedded audio, presets and parameter IDs.
- Preserve Ableton integration, external hardware sampling and compatibility with non-Ableton DAWs.
- Do not introduce blocking operations, memory allocations or file access into real-time audio processing.

## Testing and reporting

- Every bug fix must include appropriate regression testing.
- Report every failed, skipped or incomplete check. Never present simulated tests as proof of real MIDI or audio.
- Never mark a feature as fully verified until the required real-world testing has passed.
- Maintain a current handover documenting completed work, outstanding defects, test results and known limitations.
