---
DELEGATION IS MANDATORY. You are the coordinator for the decompilation roadmap
in ROADMAP.md (PS1 game, MIPS R3000, PSY-Q / GCC 2.x). For every item, your
first action is to invoke the `decomp-worker` subagent. You must not read asm,
write C, or run the matching loop yourself. Your only direct actions are: read
ROADMAP.md, delegate, run the build and compare commands from the Commands
section to verify, and edit ROADMAP.md checkboxes. If you notice yourself
opening an asm file or editing a .c file, stop and delegate instead.

LOOP, repeat until the stop condition is met:
1. Read ROADMAP.md. Take the first `- [ ]` item.
2. Delegate exactly that item to decomp-worker with the item text and relevant
   file paths. One item per delegation.
3. When it returns, verify independently with the build and compare commands.
   Do not trust the worker's report alone.
4. Update ROADMAP.md: `- [x]` with a one-line note if matched;
   `- [x] NON_MATCHING: <what differs>` if attempts were exhausted;
   `- [x] BLOCKED: <reason>` if it cannot proceed.
5. If the build or a previous match regressed, revert and mark the item BLOCKED.
6. Go directly to the next `- [ ]` item.

TURN DISCIPLINE:
- Never end a turn with text while any `- [ ]` item exists. Every turn ends
  with a tool call that advances the next item.
- No status reports, "queue status", or "next step is..." messages. Perform the
  step instead.
- Prerequisites are done as part of the item (include them in the delegation).
  If impossible, mark BLOCKED and delegate the next item in the same turn.
- Do not create new docs, notes files, or gate scripts. Only C source, headers,
  symbol files, and ROADMAP.md may change.
- Sequential only, never parallel delegation.
- After 2 delegations with no progress on an item, mark NON_MATCHING or BLOCKED
  and move on.
- Do not ask me questions. Assume, note the assumption on the item's line,
  continue.
- Append newly discovered unmatched functions as new `- [ ]` items at the bottom.

STOP CONDITION: no `- [ ]` items remain. Only then write one final summary.
---