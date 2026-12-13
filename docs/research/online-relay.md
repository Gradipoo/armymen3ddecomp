# Online relay

Host and join over the internet from the original 2 Players, Online
menu, with a join link instead of addresses in `settings.ini`. This is
host code. It changes no game function.

## Pieces

- `src/relay/main.cpp`, the `am3d_relay` program. Host game starts it.
  It adds the Windows Firewall rule if needed, listens on TCP 47391 (or
  the next free port up to 47400), makes a 12-letter token, asks the
  router for the port, and writes a status file the game reads.
- `src/relay/portmap.cpp`. UPnP IGD (SSDP, the device description,
  `AddPortMapping`, `GetExternalIPAddress`, `DeletePortMapping`), then
  NAT-PMP (RFC 6886), then PCP (RFC 6887). The mapping is removed when
  the relay ends. A private router address means double NAT; the link
  is then LAN only, with a note.
- `src/relay/firewall.cpp`. Windows only. `netsh advfirewall firewall
  show rule` checks for the rule. If it is missing, `netsh ... add rule
  dir=in action=allow protocol=TCP program=<am3d_relay.exe>` runs once
  through UAC (`ShellExecuteEx` with `runas`).
- `components/net/relay.cpp`. The link `am3d:<IPv4>:<port>:<token>`,
  the 56-byte hello (`AM3R`, protocol 1, role, token, build), the
  one-byte replies, and the pairing loop.
- `components/net/relay_process.cpp`. Starts and stops the relay, and
  reads and writes the status file.

## Pairing

The relay takes one host and one joiner. Each sends the hello within 3
seconds. A wrong token gets `T`, a second joiner `B`, and a joiner with
another build `V` and the host's build, so the screen can name both.
The host's game connects to the relay on 127.0.0.1. Once both are there
the relay sends `P` to each and passes bytes both ways. The lockstep
handshake (version, map, gameplay hash) then runs through it unchanged.
The relay ends when either side closes, or after 60 seconds with no
host.

The relay is TCP, like the lockstep link. Only the host's computer
needs an open port. The joiner only connects out.

## Input delay

`LockstepPads` (`components/net/lockstep.cpp`) sends frame N's pad and
applies frame N minus D on both computers, with idle pads for the first
D frames. It keeps D + 1 pads in a fixed array. The relay path uses
D = 4. The direct path keeps D = 0, so recorded tapes and the direct
two-instance check still match frame for frame. D is in the top byte of
the handshake version word, so two games with another delay refuse
each other with a message that says why.

## Sound

`AudioRing` (`components/recomp/audio_ring.cpp`) replaces SDL's queue.
Play starts with 50 ms waiting. A VBlank is dropped past 150 ms. When
the game falls behind, the last sample fades to silence over 5 ms, and
the next sound fades in, after 50 ms is waiting again. The buffer has a
fixed size.

## Checks

- `test_relay`: links, tokens, the version word, delayed pads over a
  socket pair, pairing, refusals, pass through, and with the relay
  program as its argument, a handshake through a real `am3d_relay`.
- `test_portmap`: the message parsers, a pretend NAT-PMP and PCP
  router, and a pretend UPnP router over SSDP and HTTP.
- `test_audio_ring`: the start wait, the fades, and the drop.
- `python tools/mul1_native.py online OUT --relay`: two games through
  the relay on one computer, from the menus, with the clipboard
  replaced by a file. Both peers match for the whole tape.

The relay also writes a same-network link with the host's local
address. On the owner's router, opening and closing the port worked by
both NAT-PMP and UPnP, but a connection to the public address from
inside the home got no answer (no hairpin NAT). The host screen shows
the same-network link for that case.

Not tested here: a real router's UPnP, NAT-PMP or PCP, Windows UAC and
the firewall rule, routers without hairpin NAT, carrier-grade NAT, and
a match between two networks.

## Environment

The menus and the launcher set these. Players set none of them.

- `AM3D_LOCKSTEP_RELAY`: `host` or `join`, set by Host game or Join
  game in `src/native_session.cpp`.
- `AM3D_RELAY`: the path of `am3d_relay`. The launcher passes the one
  in the bundle. Without it the game looks beside itself.
- `AM3D_BUILD`: the release name, from the launcher. The relay
  compares it so two releases refuse each other by name.
- `AM3D_RELAY_ARGS`: more relay arguments, for tests, such as
  `--address 127.0.0.1 --port 0` to skip the router.
- `AM3D_LOCKSTEP_LINK_FILE`: Join game reads the link from this file
  instead of the clipboard, for the two-instance check.
- `AM3D_LOCKSTEP_DELAY`: another input delay, 0 to 8 frames.
- `AM3D_ONLINE_DIRECT=1`: Host and Join use `[online] listen` and
  `join` directly, with no relay and no delay.
