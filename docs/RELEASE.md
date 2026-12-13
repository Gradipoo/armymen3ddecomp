# Alpha release

This is an early test of the native Army Men 3D build. It contains no
game files. You bring your own copy of the USA disc (SLUS-00491). The
launcher reads your disc and builds the game on your computer from your
own game executable.

## What you need

- Your own disc image of Army Men 3D (USA): a `.cue` with its `.bin`
  files, or a `.iso`. Only the USA release (SLUS-00491) works.
- About 1.5 GB of free disk space for the toolchain and the build.

The zip already holds Python, the compiler (zig), SDL2 and our prebuilt
code. You don't need to install anything.

## Steps

1. Unzip the release for your system anywhere you like.
2. Start `am3d_launcher` (`am3d_launcher.exe` on Windows).
3. Choose SELECT DISC and pick your `.cue` or `.iso`, or drop the file
   on the window. The launcher reads the disc once.
4. Choose BUILD GAME. The first build translates your game executable
   and compiles it. It takes a few minutes.
5. Choose PLAY.

Arrow keys or W and S move. Enter or Space selects. A controller works
with the D-pad and the bottom face button. Escape quits when nothing is
running.

## Mods

MODS lists the installed mods with a box each. X, Enter or a click turns
a mod on or off. The game uses the mods that are on when you choose
PLAY.

- INSTALL MOD takes a `.zip`, `.7z` or `.rar`. Dropping one on the
  window, or a folder, also installs it. The new mod is on unless it
  clashes with one that is on.
- Two mods that change the same disc file cannot both be on. The
  launcher says which one to turn off first.
- Delete or Backspace twice, or the left face button twice, removes the
  selected mod.
- Escape, or the right face button, goes back.

A mod holds files in the disc's folders, such as `DATA/MUL2.TXT`. The
installer finds that folder in the archive and keeps only the files
the game can read: files the disc has, and new files with 8.3 names in
the disc's folders. `mod.log` lists what it skipped. A `.zip` opens with
Python. A `.7z` or `.rar` needs `tar` (built into macOS and Windows 10
and later), 7-Zip, unar or unrar. On Linux install `libarchive-tools`
or 7-Zip for those.

Mods are files you or other players made. Both players in an online
match need the same mods on.

SETTINGS opens the game's `settings.ini` in a text editor. It holds the
key bindings, window size, frame rate and the `[online]` addresses.
`full_view = on` in `[online]` shows your own view on the whole screen.
Both players need the same `full_view`.
`speed` in `[game]` runs the console's CPU and GPU faster, 100 to 200
percent, 200 by default. The split screen then draws about 21 pictures
a second instead of 12, and the game keeps its own pace. Online, both
players need the same `speed`.

### macOS

The build is not signed. If macOS refuses to open the launcher, run
this once in Terminal from the unzipped folder:

```sh
xattr -dr com.apple.quarantine .
```

If you approve files one at a time in System Settings instead, approve
`am3d_launcher`, `am3d_relay`, `python/bin/python3`, `zig/zig` and the
`libSDL2-2.0.0.dylib` beside the launcher. The game loads that same SDL file from the unzipped folder.
After you move the folder, the launcher offers BUILD GAME again.

The macOS build is for Apple silicon (arm64), macOS 13 or newer.

### Windows

The build is not signed. If SmartScreen stops it, choose More info,
then Run anyway. The Windows build is for x64.

### Linux

The Linux build is for x86-64 with glibc 2.35 or newer (Ubuntu 22.04
and later). It ships its own `libSDL2` beside the launcher.
If the zenity file dialog is missing, drop the disc file on the window.

## Toy mods

This release comes with six toy mods for two-player matches. The army
men are in a kid's house, where normal toys are giants. Each mod is its
own zip on this page, holding one file, `DATA/<NAME>.TOY`, made only of
our own models and settings. Install one with INSTALL MOD. Any number
can be on together, and they work on all five two-player maps.

- `toy-slipper-stampede.zip`: sudden death. After three minutes, giant
  slippers and sneakers stomp near the players. Watch for the shadow.
- `toy-bowling-ball.zip`: reach the bowling pin, aim along the yellow
  lane with Left and Right, and press X or Square to roll a giant ball
  across the map.
- `toy-lava.zip`: lava patches open where you have walked and keep
  growing, closing paths as the match goes on.
- `toy-lunchbox-drop.zip`: a giant lunchbox falls, opens, and a
  dollhouse pops up. Climb its stairs to the present on the roof for a
  flamethrower.
- `toy-bead-maze.zip`: a wire loops across the map with big beads that
  stop like buses. Walk into one to ride it. Down or Square gets off.
- `toy-letter-block.zip`: hot potato with 3 lives each. A letter block
  hangs over one sarge. Touch the other sarge to pass it before it
  drops. The last life ends the match.

Online, both players need the same toy mods on. These are early: tell
us what feels wrong.

## Hosting online

2 Players, Online works between two computers, at home or over the
internet. Both need the same release, the same mods on, and the same
`full_view` and `speed`. Nobody types an address.

On the host:

1. Choose 2 Players, Online, Host game, and a map.
2. The game starts its relay, `am3d_relay`, and asks your router to
   open a port for it. The screen then shows a join link such as
   `am3d:203.0.113.7:47391:ABCDEFGH2345`, and copies it. Select or C
   copies it again.
3. Send the link to the other player, by chat or email. The match
   starts once they join.

A player on the host's own network, such as another computer at home,
uses the second link the screen shows, under SAME NETWORK AS YOU.
Square or H copies it. Many routers do not pass their public address
back inside the home.

On the other computer, copy the link, then choose 2 Players, Online,
Join game. The game reads the link from the clipboard and joins. If
the link changes, copy the new one; the game tries it at once.

The link holds a random code. The relay turns away anyone without it,
and a link stops working when the host leaves. A new Host game makes a
new link.

Over the internet the game applies each button press 4 frames later on
both computers, so a slow connection does not stall every frame. The
sound keeps a short buffer and fades out instead of clicking when the
other player is late.

What can go wrong:

- "YOUR ROUTER DID NOT OPEN A PORT". The router has UPnP, NAT-PMP and
  PCP off, or answers none of them. The link still works on your own
  network. For the internet, turn on UPnP in the router, or forward TCP
  port 47391 (the port in the link) to this computer.
- "YOUR ROUTER IS BEHIND ANOTHER ONE". Your internet provider or a
  second router hides your computer (double NAT or carrier-grade NAT).
  The link only works on your own network.
- "THAT LINK IS FROM AN OLDER GAME". The host left or hosted again.
  Ask for the new link.
- "PLAYER 1 RUNS ..., YOU RUN ...". Both players need the same release.
- "SET THE SAME SPEED" or "SET THE SAME FULL_VIEW". Match the setting
  on both computers.

Firewalls:

- Windows: the first time you host, Windows asks once for permission
  to add a firewall rule for `am3d_relay.exe`. Choose Yes. The rule
  allows TCP into that program only.
- macOS: with the firewall on, macOS may ask to let `am3d_relay`
  accept connections. Allow it.
- Linux: with a firewall such as ufw, allow TCP port 47391.

## Where files go

The launcher keeps its work in your user data folder:

- macOS: `~/Library/Application Support/am3d/launcher/`
- Windows: `%APPDATA%\am3d\launcher\`
- Linux: `~/.local/share/am3d/launcher/`

That folder holds the files read from your disc, the built game, the
installed mods in `mods/` (the ones that are on are listed in
`mods/enabled.txt`, and copied to `active-mods/` at PLAY) and the logs
`disc.log`, `build.log`, `mod.log` and `game.log`. Delete it to start
over. The game keeps `settings.ini` beside it, in `am3d/native/`.
Nothing from your disc leaves your computer.

## Limits

- Alpha quality. The original frontend, the missions that run today and
  the 2 Players Online entry on one computer are the tested paths.
  Online between two networks, and the router and firewall steps, have
  not been tested on every kind of router.
- A `.iso` has no CD audio tracks. Use the `.cue` and `.bin` for music.
- The launcher menu uses the background and soldier from your disc, but
  its lettering is our own, not the game's font.
- The launcher builds again only after a new release or a different
  disc.

## Building a release

Maintainers: `.github/workflows/release.yml` builds the zips on every
push and uploads them as workflow artifacts. Pushing a tag that starts
with `v`, such as `v0.1.0-alpha`, also attaches them to a draft release
with this file as its notes. Publish the draft by hand after checking
it. The bundle steps are in `tools/release/`.
`fetch_python.py` pins the bundled Python, a standalone CPython build
from python-build-standalone, by version and sha256. The launcher runs
it before any Python on the system. `AM3D_PYTHON` still overrides both.
