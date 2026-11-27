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
