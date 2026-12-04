# teletext

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. In Resolume on macOS it has only been
> driven through Arena's REST API: v0.1.1 loads in Arena 7.29, and its six presets are listed,
> recalled exactly and drawn there as stills on a test picture, never watched moving. It has
> also run in [oxbow](https://github.com/stoatworks-labs/oxbow), which is a working FFGL host
> but isn't Resolume. On Windows, v0.1.0 ran in Resolume Arena 7.27.1, on software rendering;
> v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture. Everything else is measured by an offline harness that
> drives the plugin class itself in a headless GL context and reads each claim back off the
> picture: the row encoder matches an exhaustive search exactly, every output pixel is one of
> the eight colours, and a single-bit error blanks its cell without moving a row. Nine negative
> controls show that each check can fail. The numbers are under [Status](#status).

Your clip, sent as Level 1 teletext mosaic graphics, as an FFGL effect for
[Resolume](https://resolume.com) Arena and Avenue. Eight colours, chunky blocks and a
column of black wherever the colour changes, because in teletext the colour code takes
up a cell of its own. Squeezing a picture through those rules is an optimisation
problem, and the plugin solves it properly for every row it sends.

![The test card as a teletext page: a header row with a page number and a running clock, a sky in solid blue over cyan and white, a row of six colour patches each separated by a black column, and a grey ramp reduced to black and white blocks](docs/hero.png)

<sub>One frame, rendered by `txtest`, the offline harness, rather than captured from
Resolume. The test card at the defaults: 4:3, Hold Graphics on, four rows a field.</sub>

[![Teletext — a picture sent as Level 1 teletext mosaics, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=Rfbyte8kAWk)

*[Watch it](https://www.youtube.com/watch?v=Rfbyte8kAWk) (53 seconds):
the page at the defaults with its black boundary columns, Hold Graphics filling the gaps,
backgrounds off and on and Separated, one row a field tearing against all twenty-four at once,
Signal Quality falling until cells blank and stray letters appear, Freeze, Show Codes, the
header's page number and clock, Grid Fit Fill, the two error spaces and Mix down to the clip.
It's all the plugin's own output. An FFGL plugin doesn't have a window to film, so the footage
comes from this repo's offline harness (`txtest --pipe`, driven by a cue sheet) rather than a
recording of a screen, and the clips are Resolume's bundled demo media.*

<!-- downloads:start -->

## Download

**[v0.1.0](https://github.com/stoatworks-labs/teletext/releases/tag/v0.1.0)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`teletext-0.1.0-macos-universal.dmg`](https://github.com/stoatworks-labs/teletext/releases/download/v0.1.0/teletext-0.1.0-macos-universal.dmg) | 239 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`teletext-macos-universal.zip`](https://github.com/stoatworks-labs/teletext/releases/latest/download/teletext-macos-universal.zip) | 200 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`teletext-0.1.0-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/teletext/releases/download/v0.1.0/teletext-0.1.0-windows-x86_64-setup.exe) | 228 KB |
| x64 · .zip archive | [`teletext-windows-x86_64.zip`](https://github.com/stoatworks-labs/teletext/releases/latest/download/teletext-windows-x86_64.zip) | 122 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/teletext/releases](https://github.com/stoatworks-labs/teletext/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

A teletext page is 40 columns by 24 rows of character cells. A cell is a character,
or a **2×3 mosaic** of sixels in the current foreground colour over the current
background. There are eight colours. And colour **isn't stored per cell**: it's
set by a control code in the row that changes the colour from that cell onwards, and
**the control code itself takes up a cell**, which shows as background (a space)
unless Hold Graphics is on. A new background takes two codes. Every row starts white
on black, in alphanumerics.

So a teletext encoder is an optimiser working under a hard serial constraint. This
plugin runs the clip through an exactly optimal one (a Viterbi programme per row over
the decoder's own state), and the look falls out of the constraint without anyone
having to draw it:

- **The gap.** Every change of foreground colour costs a cell of background, so
  colour boundaries sit on a column of black blocks. Column 0 of every row with a
  mosaic in it is a code, because a row starts in alphanumerics.
- **Colour is rationed.** You can't change colour in adjacent cells, a new
  background costs two, and where the encoder may move the background it finds the
  trick teletext artists found: a solid boundary that costs three code cells and no
  black at all, because each code shows the background it's changing to.
- **Eight colours and 80×72 sixels**, and nothing between. A mid-tone is whichever
  of the eight is nearest, in RGB or weighted by luma.
- **Hold Graphics** fills the code cells with the last mosaic instead of a space,
  and its own bleed falls out: the held shape is drawn in whatever colours are in
  effect at that cell.
- **The page arrives as it is transmitted**: a few rows a field, in row order,
  cycling, so a moving picture updates row by row and tears between rows.
- **Bit errors** land the teletext way. Character bytes are odd-parity, so a
  single-bit error is caught and blanks the cell (and a broken colour code loses its
  colour for the rest of the row); a double-bit error passes as the wrong mosaic; and
  the row address is Hamming-protected, so an error never moves a row.

### What is drawn, and what is not

The decoder (`source/Decoder.cpp`) is the receiver's half of the standard, and it's
the reference for everything: the encoder is judged by what the decoder makes of its
bytes, and the render pass draws exactly the cells the decoder produces on the
SAA5050's 6×10-dot cell: blocks of 3×3, 3×4 and 3×3 dots, contiguous or separated
(each block losing its left column and bottom line), scaled up by whole pixels where
the frame allows.

The header row is a real row 0: page number, a service name, the page again and a
running clock, in alphanumerics with their own colour codes, drawn from a 5×7 bitmap
font of my own. No broadcaster's name appears anywhere.

### The honest limit

Hold Graphics is approximate. Under Hold a code cell shows the last mosaic
*received*, which depends on the path through the row and not on the programme's
state; the programme costs a held cell as if the previous cell were a mosaic placed
under the state's own colours, which is exact in the common case of a colour change
between two runs. Both programmes are run, with and without Hold, each byte string is
decoded for what it actually shows, and the cheaper one is kept, so the result with
Hold on is never worse than the exact optimum without it. `txtest --optimal` measures
both bounds. Alphanumeric characters are used only for the header; the encoder draws
with mosaics alone, and Level 1 only: no double height, no flash, no boxes.

## Controls

| Group | |
| --- | --- |
| **Encoder** | Error Space (RGB, Luma Weighted), Hold Graphics, Allow Background, Separated. |
| **Transmission** | Rows per Field (1–24), Signal Quality (1 clean; below it, bit errors at 0.3 × (1 − q)² of transmitted bytes), Freeze (hold the page, like the Hold key). |
| **Display** | Grid Fit (4:3 safe area centred, or Fill), Header, Page Number (100–899), Show Codes (a diagnostic: control cells tinted), Mix. |

The defaults are RGB error, Hold Graphics on, backgrounds allowed, contiguous
mosaics, four rows a field (a page every six fields, 0.12 s), a clean signal, the 4:3
safe area with the header on page 100.

The page is opaque, as a television is. The clip's alpha is ignored, so a keyed clip
comes out as a page on black, and at the default 4:3 Grid Fit the bars either side are
opaque black over the layers below.

## Presets in Resolume's preset menu

From v0.1.1, Resolume's own preset menu (the dropdown at the top of the effect's
panel) has six presets for SW Teletext. Teletext has no Preset control, so all six
are Arena-only. Each sets Error Space, Hold Graphics, Allow Background, Separated,
Rows per Field, Signal Quality and Header:

- **Clean Broadcast**: the defaults. RGB, Hold Graphics on, backgrounds allowed,
  contiguous mosaics, four rows a field, a clean signal, the header on.
- **The Gap Laid Bare**: Hold Graphics and Allow Background off, so every colour
  change shows its black column.
- **Slow Tear**: one row a field, so the page takes nearly half a second to come
  round and a change tears its way down the page.
- **Bad Reception**: Signal Quality 0.45, about 9% of bytes errored: blanked cells,
  colours lost for the rest of a row, the odd stray letter.
- **Separated Grid**: separated mosaics, no header.
- **Live Luma Mosaic**: Luma Weighted error space, all 24 rows a field (no tear),
  no header.

`presets/arena.json` has the exact names and values; the
[user guide](docs/USER-GUIDE.md) says what each control does.

There's nothing to install: the first time Arena or Avenue loads Teletext, it
writes them into `Documents/Resolume Arena/Presets/Video Effects/SW Teletext/`
(Avenue's own folders in Avenue) before Resolume reads that folder. Loaded anywhere
but Resolume, it writes nothing. No preset touches Grid Fit (that's your framing),
Page Number (that's your page), Freeze (a performance hold), Show Codes (a
diagnostic), Mix or Arena's Opacity. Teletext only replaces a preset it wrote and
you haven't changed: edit one and yours stays, delete one and it stays gone. Delete
the `SW Teletext` folder to get them all back, or set `STOATWORKS_ARENA_PRESETS=off`
to stop it writing anything.

## Status

**v0.1.1, and still early days.** v0.1.0 came out on 24 September 2026, the first
release: a universal macOS bundle and a Windows x64 DLL, with a
[user guide](https://stoatworks-labs.com/software/teletext/guide/) and a
[browser demo](https://teletext-demo.stoatworks-labs.com/). v0.1.1 adds the presets
above, and:

- It loads faster. Creating the effect ran a shell command (3–5 ms in the harness);
  it now takes 11–25 µs and makes no folder, and the log works when your home
  folder's name contains an apostrophe (before, nothing was ever logged).
- It gives Resolume's drawing state back exactly as it found it, and state Resolume
  leaves behind no longer throws it off. Before, it could draw a wrong page or
  nothing at all: a host that left a pixel buffer bound made every draw fail.
- It's lighter on the GPU and the CPU. The sixel means are only read back on a draw
  that sends a field, so not on Resolume's repeat draws of one moment, not on a
  frame inside a field already sent and not while Freeze is on, and a row whose
  picture hasn't changed isn't encoded again. At 4K drawn three times an instant, as
  Resolume does, a frame went from about 7.6 ms to 2.3 ms; under Freeze from 7.85 ms
  to 0.17 ms.
- If the host's clock jumps back (a restart, a scrub, a looping clock), the page
  picks up the new picture at the next field. Before, it froze for as long as the
  clock had been running. The browser demo's Restart is fixed the same way.

The picture itself hasn't changed: on opaque sources, 12 renders and 2 `--pipe`
streams are byte for byte v0.1.0's.

**macOS, v0.1.1 in Resolume Arena 7.29**: Resolume has only driven it through its
REST API. It loads, and every one of the six presets is listed under SW Teletext and
recalls exactly the values `presets/arena.json` asks for, read back through the API.
Each was drawn there as a still on a test picture; none was watched moving, so the
transmission, and the fixes above, are proven by the harness, not in Resolume.

### Measured offline, on macOS

`tools/verify.sh` passes on this Mac (M4 Max, macOS 26.4; v0.1.1 on 26.4.1) against
a fresh universal Release build, running every picture check at **two rasters**,
320×180 and 1280×720. From v0.1.1 that's ten checks at each raster (six before),
plus a construct step, a repeat step and the Arena presets step. What it
establishes, in numbers (the same at both rasters unless shown):

| check | result |
| --- | --- |
| `--optimal` | on 24 random rows of 3–8 cells (half the sixels pure palette colours, half arbitrary), in both error spaces, the programme's realised cost **equals** an exhaustive search over every control placement, exactly, in integers; with Hold on the realised cost is never above the hold-off optimum and never below the exhaustive search with Hold in its alphabet (gap **0** on every row); the one-cell-lookahead greedy encoder is worse on 12 of the 24 |
| `--gap` | a red-then-blue row, foreground only: control cells at exactly **{0, 20}**, every other cell a full mosaic of the right colour, the boundary cell black on the picture; red then blue-on-red: exactly **{0, 18, 19}** — New Background then the colour; red then blue with backgrounds allowed: **0** of the row's pixels off the target colour — the boundary is free |
| `--palette` | **0** of 921,600 pixels (57,600 at 320×180) off the eight colours in four renders (both grid fits, contiguous and separated), **0** pixels in a non-uniform sixel, 8 colours seen |
| `--separated` | on 912 full white mosaic cells per render, **0** of 656,640 / 820,800 pixels (4:3 / Fill at 1280×720) disagree with the stated gutter, and every cell has exactly 28 × kx × ky white pixels; at 320×180 (fractional scale) 0 of 27,360 / 36,480 |
| `--carriage` | at 60 fps for 17 frames, 5 rows a field, all **24** rows show the frame the harness's own field arithmetic predicts, identically through a resize to another raster halfway; at 24 fps (two or three fields a frame) likewise |
| `--parity` | a forced single-bit error: parity fails, **all** the cell's pixels are its background, **0** pixels change outside the cell; a forced double-bit error: parity passes, the mosaic changes (0x60 → 0x63), 0 pixels off the palette, 0 change outside the cell; at Signal Quality 0.3, 124 of 960 cells fail parity and 0 pixels leave the palette |
| `--readback` | from v0.1.1: the moving card, 40 frames at 60 fps drawn three times an instant: **33** read-backs in 120 draws, one for each frame that reaches a new field, and the picture byte for byte the one drawn once; then Freeze: **0** read-backs in 60 draws; a still at 25 fps, 24 rows a field: **24** rows encoded in all; the moving card the same: 134. v0.1.0: 120, 60, 936 and 936 |
| `--rewind` | from v0.1.1: 24 rows a field, two seconds of red, then the clock back to 0 and three frames of green: **24** of 24 rows green (v0.1.0: 0, the page waited for the clock to catch up); a step back of two frames (1.7 fields) waits, and the next frame past it brings in all 24 |
| `--clock` | from v0.1.1: three hosts (milliseconds an hour in, as Resolume sends them; seconds an hour in; milliseconds from 0) with the unit left to the plugin's vote: from the sixth frame the page is on exactly the host's field every frame, and the header reads the host's own time. v0.1.0 passed it too; it's kept as a regression |
| `--glstate` | from v0.1.1: before every draw a host state that is none of the defaults (blend, depth test, scissor and culling on, its own program, vertex array, buffers and textures on four units, pixel pack and unpack buffers bound, odd alignments and row lengths, a clear colour, a separate read framebuffer) comes back unchanged, from InitGL too, and the picture is **0** bytes off a clean context's. v0.1.0: 11 items changed, 151,146 of 230,400 bytes off (2,320,020 of 3,686,400 at 1280×720), every frame failed with the host's pixel buffers bound, and InitGL changed 4 items |
| construct | from v0.1.1: the process's first constructor takes **11–25 µs** and makes no log folder; the first line logged makes it, through a folder name with a quote in it too. v0.1.0: 3,076–5,066 µs, a shell error and nothing logged under the quoted folder |
| repeat | at 320×180, 40 frames of the moving card, Signal Quality 0.5, two rows a field, each drawn three times: byte for byte the 40 drawn once (and frame 39 differs from 40, so the comparison can see a difference). v0.1.0 passed it too |
| Arena presets | from v0.1.1: the preset XML compiled in is what `presets/arena.json` says (the preset kit's `build . --check`) |
| `--negative` | nine perturbed models — a greedy encoder, codes that take no cell, the sixel mean instead of a colour, Show Codes on, the gutter on the other side, every row every field, a decoder that ignores parity, a double error on one bit twice, errors that move rows — each **fails** its check |
| mutation | one character of the shipped GLSL (the middle sixel row ending at line 6 instead of 7) was caught by `--palette` at both rasters (207 non-uniform pixels at 320×180), then reverted |
| `tools/sweep.py` | all **12** controls measurably change the picture, at 320×180 and 480×270 |
| shaders | all 3, as the plugin assembles them, compile through `glslc` |
| `--pipe` | 2.5 frames in, exactly 2 out; an unknown cue refused (exit 2); a closed stdout exits 1, not SIGPIPE |
| the bundle | universal (`x86_64 arm64`), exports `plugMain`, ad-hoc signs; `oxbow` reports `SW Teletext` / `TX01` / `effect` and renders 120 frames through `plugMain` |

Render cost at the defaults, best of three runs of 60 frames after a warm-up,
`glFinish` both sides, on a GPU and CPU shared with other builds (the v0.1.1
`verify.sh` run): **0.466 ms** at 720p, **0.706 ms** at 1080p, **0.998 ms** at
1440p, **2.056 ms** at 4K (v0.1.0: 0.67, 0.86, 1.42 and 2.98 ms). The figure
includes the 80×72 read-back (the one stall) on each frame that sends a field and
the CPU encoder for the rows those fields carry whose picture changed; not the
source upload. With all 24 rows a field at 30 fps it's 0.82 ms at 720p and 2.84 ms
at 4K (v0.1.0: 3.35 and 5.45 ms). The bench card is mostly still, which flatters the
row cache; on noise, where every row changes, v0.1.1 still saves about 1.5 ms a
frame. macOS figures only.

### Not established

**In Resolume on macOS it has only been driven through Arena's REST API** (above):
it loads, and its presets list, recall and draw as stills. Everything in the table was
compiled, rendered and measured offline against the plugin class itself in a headless
CGL context, plus an `oxbow` load. How the twelve controls read in Arena's inspector,
the page arriving row by row in Arena's own window, what the host's clock does to the
field counter over a long session, and whether the read-back stall is felt on a busy
composition haven't been tested.
On Windows, a build of v0.1.0 loads, registers and renders in Resolume Arena 7.27.1 on software rendering (win-lab, Mesa llvmpipe, no GPU, 2026-09-24), with all 18 host controls matching the declaration, and Arena's log stays clean: 8 of the fleet Arena gate's 9 checks, in two runs. The ninth, controls, read Rows per Field and Freeze as dead both times, because the gate holds a still picture: a still page comes round in under a second at any Rows per Field, and a frozen still is the same still; `--carriage` measures the first and the sweep the second. Software rendering says nothing about a GPU or about speed. v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture.
I've seen the look on the synthetic test card and, through the harness's `--pipe`,
on Resolume's bundled demo clips for the project video. Eight colours and nothing
in between means a dark clip loses its mid-tones to black, so the guide says to lift a
dark clip with a brightness effect ahead of this one. The separated gutter follows
jsbeeb's reading of the SAA5050, not the datasheet figure. No OpenFX port, and no
Preset control: the six presets are only in Resolume's own menu.
There's a [user guide](https://stoatworks-labs.com/software/teletext/guide/). The
[browser demo](https://teletext-demo.stoatworks-labs.com/) runs the plugin's own
shaders and reads the sixel means back as the plugin does, but its CPU half (the
encoder, the transmission and the decoder) is a hand port to JavaScript, and nothing
checks a port but a reader.

## Build

Needs CMake 3.15+, a C++17 compiler, and the FFGL SDK submodule.

```bash
git clone --recursive https://github.com/stoatworks-labs/teletext
cd teletext
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build     # into ~/Documents/Resolume Arena/Extra Effects
```

macOS builds are universal (Apple Silicon + Intel) by default; add
`-DCMAKE_OSX_ARCHITECTURES=arm64` for a faster dev build. Windows needs GLEW via vcpkg.

## Building and testing

The offline harness renders the plugin class itself, headless, on a synthetic 60 fps
clock:

```bash
./build/txtest --out /tmp/frame.png --size 1920x1080   # the test card
./build/txtest --list                                  # every control, kind and default
./build/txtest --optimal                               # the encoder against an exhaustive search
./build/txtest --gap --palette --separated             # each claim, measured on the picture
./build/txtest --carriage --parity
./build/txtest --readback --rewind --clock --glstate   # Resolume's habits (v0.1.1)
./build/txtest --construct                             # alone, or first: the constructor takes µs
./build/txtest --out /tmp/f.png --frames 40 --repeat 3 # every frame drawn three times, as Resolume does
./build/txtest --negative                              # and the checks can fail
./build/txtest --bench                                 # 720p through 4K
python3 tools/sweep.py                                 # no control is silently dead
python3 demo/tools/check_shaders.py                    # the browser demo's shaders are the plugin's
tools/verify.sh                                        # all of it, on a fresh universal build
```

Every check takes `--size`; run it at 320×180 as well as the raster you care about.
Footage goes through the plugin itself with `--pipe`, in the fleet's frame format:

```bash
ffmpeg -i in.mov -f rawvideo -pix_fmt rgba - \
  | ./build/txtest --pipe --size 1920x1080 --script cues.txt \
  | ffmpeg -f rawvideo -pix_fmt rgba -s 1920x1080 -i - out.mov
```

The presets in Resolume's menu are written by hand in `presets/arena.json`.
`arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under
`presets/arena/`, which is committed and compiled into the plugin, and
`tools/verify.sh` checks it is current.

See [`CLAUDE.md`](CLAUDE.md) for the full command reference and
[`AGENTS.md`](AGENTS.md) for the model and the traps.

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT — see [LICENSE](LICENSE).
