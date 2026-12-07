# Free control after Cross

A tap of Cross, from VSync 12 through 28, dismisses the objective text.
The following frame shows a green soldier from behind, a fence, and
trees. `after-cross.sstate` is that state. It stays under `build/`.

From that state, 150 VSyncs with no button leave the scenario actor at
`0x3b640`, `0x1f29f`. The same run with Up held moves it to `0x3b899`,
`0x1fdd1`. The third word moves from `0x871` to `0x7fa`. The pad word
at `0x800dd74c` becomes `0x10` while Up is held and stays 0 when no
button is held. The game stores the injected button.

## The writer

A write watch on `0x80139f6c` and `0x80139f70` during Up hits
`0x8004a0ec` and `0x8004a100`. Those stores are inside `FUN_8004a06c`.
`ra` is `0x80042314`. `s1 + 0x18` is the watched address, so `s1` is
the scenario actor.

`lh` at `0x8004a0d8` reads the signed half at `s1+0x19c` and adds it
to `+0x18`. `lh` at `0x8004a0e0` reads `+0x19e` and adds it to `+0x1c`.
The third word at `+0x20` adds the half at `+0x1a0` and the word at
`+0x1a4`. The third store is the delay slot of `bne` at `0x8004a110`,
so it runs on both sides. The side of that branch is not taken here.

Another writer, `0x8002f9a4`, also stores the actor words. Its `a1`
is `0x80139f54`. The first hits still hold the old position, so the
added half is 0 until Up has been held. The 150-frame totals are
`+601` and `+2866`. This note does not list each half.

The halves at `+0x19c` are the per-tick velocity. Their producer is
not this block. The diagnostic mover is not replaced.
