# Presentation frame blending

Host presentation only. The guest still gets one VBlank credit and one
pad word per 1/60 s of wall time, so tapes, replays and lockstep are
unchanged. Hidden runs do not blend.

## What is drawn

Between two VBlanks the window may draw up to `fps` pictures, 60 by
default and up to 360. Alpine and MUL1 draw a new scene every second
VBlank. Each scene is one linked list of 256 words or more sent through
DMA2. Lists double-buffer at `0xca914` and `0xccd14`.

The runtime records every RTPS and RTPT projection: the code address,
the input vertex (VXY, VZ), the translation (TR) and the screen XY. The
game projects frame N+1 after it sends list N and before the next
VBlank. So the projections that belong to a list are the ones made
before its DMA2 submission. Cutting them at the VBlank paired each list
with the next frame's projections, and every move was zero.

Screen XY reaches the packets through SWC2 to the scratchpad and CPU
copies. A store address tag covered 227 of 1,692 primitives. So a
packet position is matched to a projection by value. The same code
address and input vertex find the point in the previous scene. When one
input has several projections (one model drawn twice), the one with the
nearest translation is used. A primitive moves only when all its
positions have exactly one match and none moves more than 64 pixels.
Particles at `0x8006ec84` move farther and stay where the new scene put
them.

The new scene draws into the buffer that was shown before its batch.
The blend draws that list over the VRAM from before the batch, with the
positions moved from the previous scene toward the new one. A picture
at t = 0 shows the previous positions and t = 1 is the new scene. The
game would show the new scene only at its next flip, so the blend fills
that wait. It does not add a frame of lag.

## Shared corners

A refused primitive can share a corner with a moved neighbor. The
moved neighbor's edge then leaves the refused one, and the background
shows through as a thin line. The owner saw these as flickering gray
lines in the first mission. A second pass now collects every moved
position (old XY to new XY). Each position of a refused primitive whose
new XY equals a moved position takes that same move. The primitive
still does not move as a whole. Only the corners it shares move, so the
edge stays closed. `shared` counts those corners. Case 10 of
`tests/test_frame_blend.cpp` checks a quad that shares two corners with
a moving triangle.

## Closing cracks

Neighbours that both move do not always share a corner. A long edge can
sit beside two short ones, and the middle corner does not stay on the
long edge while it moves. The rasterizer can now record which command
last drew each pixel (`Gp0Coverage`). Fills do not count. Frame B keeps
its coverage. After each blended picture, `close_blend_cracks` finds
runs of one or two pixels that no command drew, between pixels of two
different commands, where B itself drew. Each such pixel takes the
colour of the pixel beside it. A hole inside one textured command, such
as the clear texels of a tree card, stays open. A gap B also has stays
open.

A temporary census rendered every blend at t = 0.5 with the clear fill
swapped for magenta. It counted magenta pixels in runs of one or two
with no magenta within two pixels in A or B. On a 1,150 VBlank Alpine tape that
turns left and right after the briefing (506 blends, SDL dummy video),
closing cut that count from 10,057 to 8,828. Crops of the largest
remaining marks show tree cards crossing each other, which is the
motion itself and not a crack. Plain frames show no lines. Rasterizing
one captured Alpine scene took 1.751 ms, and 1.757 ms with coverage and
closing (Apple M3, Release).

Our NEW GAME used to start Alpine. The owner played that build, so these
tapes cover the scene the owner saw.

## Moved origins

The owner reported terrain textures that slosh in Depot Run. A
temporary map painted each blended primitive by what the blend did to
it. On most blends about 80 percent of primitives moved. On some
blends while walking, nearly all the ground stayed at B, so for one
game frame the ground froze and then jumped. On frame 3348 of a 3,900
VBlank frontend tape into Depot Run, 1,248 of the 2,706 inputs at the
terrain RTPT site `0x80072884` were missing from A. Sites `0x8007216c`
and `0x800722b8` had the same misses. TR changed between the two
frames from (-6347, 3723, -2743) to (-6617, 3552, -1926). Every
missing input except 27 was in A with 1024 more in VY. The game draws
the ground around a local origin, and that origin moved one cell. The
27 others are a new row at the far edge.

Now, when one site has at least 16 inputs of B missing from A,
`prepare_frame_blend` votes on the input difference between 16 of those
misses and every input of that site in A. It checks the best four
differences against every miss. The one that finds more than half of
them is used for the rest of that site. The 16 misses keep a site of a
few new vertices from taking a shift. On frame 3348, moved primitives
went from 272 to 637 of 896. A normal blend just before it moves 726 of
916.

Some held primitives share two or more corners with moving ones, but
not all of them. Their other corners stayed at B while the rest moved,
which stretched the texture. Such a corner now takes the mean motion of
its primitive's moving corners. The motion is kept per screen XY and
averaged over every primitive that has it, so neighbours stay joined.
It needs at least two moving corners and at least half of the corners.
On frames 3340 and 3348, 85 and 142 corners moved this way. The cost
per picture was not measured again.

## Even steps

The owner played the build with moved origins and said the ground was
worse: still shaky, with more white lines. A temporary dump wrote every
picture the window showed on the Depot Run tape (SDL dummy video, 60
pictures per second). Two timing faults showed.

t came from host wall time: when the host received A and B, and when
the picture started. Scenes came every second VBlank, but pictures
showed t = 0.01 and then t = 0.38 on every scene. The measured span was
about 2.6 VBlanks, because a heavy guest VBlank delays when the host
receives a scene. So the ground moved 0.38 of a step and then 0.62, on
every scene. t now counts VBlanks. Each scene keeps the VBlank it
arrived on. A picture's place in its VBlank is its index times the
picture period. At 60 pictures per second the dump then showed t = 0
and 0.5 on every scene, the same on every run.

A picture that would be late showed B, a whole step ahead, and the
next picture went back to t = 0.5. In 901 pictures, 33 were late. A
late picture now shows A until halfway and B after. VRAM still holds A
in the other buffer until the next batch, and the dump showed a whole A
between its neighbours. So the picture never moves backward.

The same dump counted cracks after closing, over 896 pictures from
VBlank 3000. Pixels that no command drew, where B drew, with drawn
pixels on both sides: 185 with moved origins and mean corners, 186
without mean corners, 189 with neither. Most other undrawn pixels are
sky above a moving horizon, where the clear fill is the right colour.
So the dump did not show more white lines. Thin runs of an earlier
command between two later ones were 509,142 with moved origins and
498,574 without, against 489,672 in the B pictures themselves. That
count is mostly ordinary ordering inside B and does not settle it.

## Flat ground

The owner then said the ground still shifted a lot in one area while
moving, and that it did not shift with `--interpolate off`. The owner
recorded that area (`build/ground-shift.pads`, 4,514 VBlanks, sha256
e9953ccf7f2a479d2f4d91da84b16d6ff12045481500bf6a624175416c6a00cf).
It is the Depot Run village, with flat ground, a scene every four
VBlanks and about 2,000 primitives.

A temporary check drew each blend at t = 0 and compared it with A as
the game drew it. Where matching works, the mean difference per pixel
was about 0.2 against about 2.2 between B and A. On some scenes it was
1.55, so t = 0 sat about half way to B, and the ground jumped. Three
causes were found.

- The origin moved one cell, but on flat ground every vertex has one
  height. At VBlank 3501 the shift (1024, 0, 0) found 2,555 of 2,595
  inputs at site `0x80072884` in A. With no shift, 1,856 still found an
  input in A: the point one cell over. The shift was used only for the
  739 misses. It is now chosen against every input of the site, and a
  site that takes it uses only the shifted input.
- The ground projects one point at sites `0x80072884`, `0x8007216c` and
  `0x800722b8`. A sometimes drew it at fewer sites than B. A miss now
  tries the same input at any site, with the nearest translation.
- Two points of B on one pixel made the pixel ambiguous. Mostly they
  were one model point rounding apart, or a ground point behind a model
  point. Places within two pixels now count as one. Otherwise the
  primitive takes the place that moves most like its other corners,
  within 16 pixels summed per corner.

While turning, up to 1,415 primitives moved more than 64 pixels in one
scene. max_shift is now 128.

The ratio below is the t = 0 difference over the B difference, on the
owner's recording after VBlank 1000 (923 blends). Before the shift fix,
the scenes near VBlank 3500 were at 0.54 to 0.73.

| Change | Mean ratio | Blends above 0.3 | Primitives that blend |
| --- | --- | --- | --- |
| Shift on every input, any site, near places | 0.104 | 26 | |
| Same, max_shift 128 | 0.103 | 20 | 88 percent |
| Same, place chosen by the other corners | 0.095 | 13 | 91 percent |

The Depot Run tape from the start gave 0.115 with max_shift 64 and 128.
Remaining blends above 0.3 still move about 90 percent of primitives.
The owner then played this build in the same area and said the ground
was steady.

The late picture that shows A also needs A's view to be a buffer of the
same size. Before the first scene it can be empty, and showing it
stopped the session with "invalid display view".

## Split screen

The owner recorded a MUL1 match from the original menus
(`build/mul1-frontend.pads`, 12,832 VBlanks) and said the picture was
very shaky. The match draws one picture in two GP0 batches into the
same buffer, one VBlank apart. The first batch flips the display. It
sets the bottom drawing area (E3 `0x01e000`, E4 `0x03bdff`, E5
`0x03c000`) without drawing, then draws the top half (rows 0 to 119).
The second batch does not flip and draws the bottom half (rows 120 to
239). All projections arrive with the first batch. A new picture comes
every 6 or 7 VBlanks.

The blend took each batch as a whole picture. For one VBlank it showed
the new top half over an old bottom half, then the next batch, which
does not flip, turned blending off and the display went back to the
previous picture. That repeated on every picture.

Now a batch counts the rows of the drawing area that took most of its
command words. A batch that does not flip and draws inside the buffer
of a picture still being drawn joins it. A picture is whole when its
rows cover its buffer. A new batch for another buffer ends an
unfinished picture as it is.

A joined picture is not blended. Both views project the same world
points into the same screen range and differ only by the GPU draw
offset, so a point cannot be matched to its own view. A temporary t = 0
check with the views joined moved about 62 percent of primitives, but
the bottom view, which barely moved, came out at 4.5 against 0.02 for B.
The split screen now shows each picture as the game displays it.

On the owner's Depot Run recording the t = 0 check gave 1,095 blends,
mean ratio 0.105, 32 above 0.3 and 92 percent of primitives moved, both
with and without this change.

## Online full view

A full view picture is two scene lists, as in the split screen. View 0
is sent at the end of the frame and flips the display. View 1 follows
one VBlank later. Both are full height, and the list of the view not
shown draws nothing. A host batch often holds the end of one picture
and the start of the next, so a batch is not a picture.

The runtime tags each view's list as it enters the GP0 stream, with
where it starts and how long it is. Projections are cut only at view
0's list, because the game projects the next picture before it sends
view 1. While a view's rectangle is set (`0x800247ac` for view 0,
`0x80024858` for view 1) its projections are kept only when it is the
shown view. Any other rectangle or the frame's list ends that.

The host makes a picture from the batch words up to the end of the
shown view's list. View 0's list gives the buffer (the display before
its flip) and the projections. View 1's list takes those from the last
view 0 list.

Measured on the first 2,500 VBlanks of `build/mul1-human-win1.pads`,
SDL dummy video, with a temporary t = 0 check (not committed):

| Run | Blends | Primitives moved | Median ratio | Mean ratio |
| --- | --- | --- | --- | --- |
| Slot 0 | 431 | 91.2% | 0.097 | 0.167 |
| Slot 1 | 431 | 95.5% | 0.237 | 0.268 |
| Slot 0, pads swapped | 477 | 94.0% | 0.240 | 0.296 |
| Slot 1, pads swapped | 477 | 93.7% | 0.115 | 0.177 |

The ratio is how far the t = 0 picture is from A, over how far B is
from A. The player who moves gets the lower ratio in either slot. The
other player barely moves in this tape, so B is close to A and what
does not blend (animation, particles) weighs more. A first try took
each batch as a picture and guessed the hidden one from the flip. Slot
1 then had runs of 1,200 VBlanks with no blend and a median of 0.28.

Hidden runs do not record projections, so lockstep and replays do not
change.

## Measured

`build/frontend/alp/t209.tape`, Alpine, 209 VBlanks, SDL dummy video
driver, Apple M3, Release build.

| Run | Wall time | Blended pictures | Cost each |
| --- | --- | --- | --- |
| `--interpolate off` | 5.05 s | 0 | |
| `--fps 60` | 5.27 s | 205 | 3.3 ms |
| `--fps 280` | 5.04 s | 475 | 3.1 ms |

Game-state logs are identical at 60 and 280. While the camera moves,
about 70 percent of primitives blend (for example 671 of 904 at VBlank
152). The lower half of blended pictures shows about one more
background pixel per picture than the plain scenes, from rare cracks
where a near polygon was refused and its neighbor moved. These were
measured before the shared corner pass and are not measured again.

The same build without optimization took 18 to 20 ms per blended
picture, more than a VBlank. A picture that would not finish before the
next VBlank is not blended, so a slow host never slows the game. See
"Even steps" for what it shows instead. Single-config builds now default to Release. A 6,265
frame keyboard tape gives a byte-identical checkpoint log at -O0 and
Release (152 s against 38 s hidden).

## Open

- A scene that stops coming (a loading screen) falls back to the plain
  display after eight VBlanks.
- Menus draw smaller lists and do not blend.
- The split screen does not blend. Blending it needs each projection
  tagged with its view.
- Not compared with any retail output. It is a host feature, not a
  retail behavior.
