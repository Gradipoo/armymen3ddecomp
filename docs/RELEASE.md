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
`am3d_launcher`, `python/bin/python3`, `zig/zig` and the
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

2 Players, Online works between two computers. Both need the same
release, the same mods on, and the same `full_view` and `speed`.

On the host:

1. Choose SETTINGS. Under `[online]` set `listen = 0.0.0.0:47391`. The
   default, `127.0.0.1`, only accepts a player on the same computer.
2. Choose Host game. The game listens on TCP port 47391.
3. The first time, your system may ask to let `am3d_game` accept
   connections. Allow it. On Windows choose Allow access, with an
   administrator account. If your network is set to Public, tick
   Public networks too.
4. For a player outside your home network, forward TCP port 47391 on
   your router to this computer. The game does not open router ports
   itself.

On the other computer set `join` to the host's address and port, such
as `join = 192.168.1.20:47391`. Use the host's local address on the
same network and its public address from outside. Then choose Join
game. It keeps trying until the host answers.

If the joiner waits and never connects, check that the host chose Host
game, the router's port forward, and the firewall. On Windows, choosing
Cancel at that first question blocks the game from then on. Open
Windows Defender Firewall, Advanced settings, Inbound Rules, delete the
block rules for `am3d_game`, and host again to be asked again. On
Linux with a firewall such as ufw, allow TCP port 47391.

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
  the 2 Players Online entry on localhost are the tested paths.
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
