---
name: coordinate-decompilation
description: Coordinate parallel specialist subagents for substantial Army Men 3D decompilation. Use at the start of feature work and again after each integration checkpoint.
---

# Coordinate decompilation

`docs/PLAN.md` chooses the mission. This skill says how to staff it.

## Start

1. Read `docs/HANDOFF.md` and `docs/agents/delegation.md`.
2. Pick the next unblocked chain step.
3. Split independent work. Two or three tasks is the normal set. One task stays with you only when the others are blocked or trivial.
4. Assign disjoint files. Shared emulator, browser, or savestate use is one owner.

## Assign

Each brief states outcome, inputs, file ownership, evidence, and what not to touch. Specialists are `.cursor/agents/decompiler.md`, `gameplay.md`, `assets.md`, `sdk.md`, and `verification.md`.

Invoke the real subagent tool. Do not write their reports yourself and call that delegation. Use a worker type the tool accepts. If the specialist name is rejected, pass that specialist's file as the brief. Prefer the configured model. On a credit, permission, or availability error, retry once with an available model and record both attempts. Do not count the failed launch as a worker.

## Integrate

Review decisive evidence as each worker returns. Do not wait for the whole set. Commit on the coordinator branch when the session rules allow it. Update `docs/agents/delegation.md` with role, worker type, model, result, and next assignment. Reassign anyone who is idle. Keep two or three workers when independent work remains. A passing test is not a stop.

## Context

The repo is the memory. A brief names the outcome, addresses, files, notes, acceptance, and constraints. It does not include the roadmap or the parent transcript. A worker reply names what changed, the addresses, the files, the check, and the next dependency. Disassembly and dumps stay in `build/` or a research note.

Resume a worker only while its context still helps. Start a fresh one when the assignment is done or the history is large. Do not keep a worker only to fill a count. Use a stronger model for an ambiguous function. Use a faster model for a known leaf, a test, or a structured extract.

When usage is visible, aim near 50k to 100k for the coordinator and 25k to 80k for a worker, and hand off around 100k to 150k. If usage is not visible, record the repeated search and change method. Do not invent a token count. A finished investigation, a finished worker, a commit, a passing test, an identified discrepancy, or a checkpoint is not a stop. Continue to the next unblocked piece. Stop only for a reason stated in AGENTS.md.

At a checkpoint, `docs/HANDOFF.md` lists branch, commit, chain stage, what plays, the last verified piece, the blocker, the next two or three tasks, worker state, evidence paths, and test status. Do not copy old research into it. A fresh parent session exists only when a tool can start one. That limit is not a stop.

## Priorities

After each integration, staff the largest original path that can run. Do not keep a stale assignment, and do not split one stop into one worker per missing register. Movement, soldier rendering, and camera or collision proceed together when their files are disjoint. A worker implements and tests when the evidence is enough. A report alone is not the outcome when the brief allows code.

Reconstruct a shared piece once: animation playback, model decode, actor state, camera projection, SDK transforms, and resource loading. Do not start a second copy.

When translated execution stops, try a shared runtime or SDK body, then original initialization, then one coherent retail state image, then a wider build-time translation, then rerun that same path. A small memory window is for one known field, not for growing the same object by the next load. Fix a shared translator rule instead of an address exception. Manual reconstruction of the missing input is the fallback, and the handoff says why. A break is not the next handler until retail reaches that instruction from the same entry. One retail run and one translated run record many boundaries. Compare those traces and investigate the first mismatch. Do not assign one emulator session per successive call. Concurrent translator runs use separate output directories. Update `docs/PLAN.md` only when the mission order changes.

Static translation may run an unresolved original function. Readable reconstruction continues beside it and replaces the generated body. One simulation. Generated C stays in `build/`. Do not add an interpreter, a JIT, a BIOS, or an emulator to the gameplay target. The native path stays the execution architecture until `docs/PLAN.md` records a Stage A pass.

The November 27 split is the Stage A pilot: static recompilation of a whole original path, a native override where a readable body exists, and one automated function batch beside it. Do not hand-follow the next greensarge command or the next unset GTE register. Alpine movement, camera, and collision stay the gameplay milestone. Revise that split when a blocker moves. Those weights are not token budgets.
