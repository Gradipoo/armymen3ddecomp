# Alpha release

This is an early test of the native Army Men 3D build. It contains no
game files. You bring your own copy of the USA disc (SLUS-00491). The
launcher reads your disc and builds the game on your computer from your
own game executable.

## What you need

- Your own disc image of Army Men 3D (USA): a `.cue` with its `.bin`
  files, or a `.iso`. Only the USA release (SLUS-00491) works.
- Python 3.9 or newer. On Windows, install it from python.org and keep
  the `py` launcher option on.
- About 1.5 GB of free disk space for the toolchain and the build.

The zip already holds the compiler (zig), SDL2 and our prebuilt code.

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

SETTINGS opens the game's `settings.ini` in a text editor. It holds the
key bindings, window size, frame rate and the `[online]` addresses.
`full_view = on` in `[online]` shows your own view on the whole screen.
Both players need the same `full_view`.

### macOS

The build is not signed. If macOS refuses to open the launcher, run
this once in Terminal from the unzipped folder:

```sh
xattr -dr com.apple.quarantine .
```

If you approve files one at a time in System Settings instead, approve
`am3d_launcher`, `zig/zig` and the `libSDL2-2.0.0.dylib` beside the
launcher. The game loads that same SDL file from the unzipped folder.
After you move the folder, the launcher offers BUILD GAME again.

The macOS build is for Apple silicon (arm64), macOS 13 or newer.

### Windows

The build is not signed. If SmartScreen stops it, choose More info,
then Run anyway. The Windows build is for x64.

### Linux

The Linux build is for x86-64 with glibc 2.35 or newer (Ubuntu 22.04
and later). It ships its own `libSDL2` beside the launcher.
If the zenity file dialog is missing, drop the disc file on the window.

## Where files go

The launcher keeps its work in your user data folder:

- macOS: `~/Library/Application Support/am3d/launcher/`
- Windows: `%APPDATA%\am3d\launcher\`
- Linux: `~/.local/share/am3d/launcher/`

That folder holds the files read from your disc, the built game and
the logs `disc.log`, `build.log` and `game.log`. Delete it to start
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
