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

Invoke the real subagent tool. Do not write their reports yourself and call that delegation.

## Integrate

Review decisive evidence. Commit on the coordinator branch when the session rules allow it. Update `docs/agents/delegation.md` with role, task, result, and next assignment. Reassign anyone who is idle. A passing test is not a stop.
