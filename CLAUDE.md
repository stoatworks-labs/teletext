# teletext

A picture sent as Level 1 teletext mosaic graphics, as an FFGL **effect** for Resolume
Arena/Avenue. C++/GLSL, CMake MODULE → universal `.bundle` (macOS) + Windows `.dll`. MIT.
v0.1.0 released 2026-09-24; v0.1.1 next (the Arena presets and the host fixes). On macOS
Resolume has only driven it through REST (Arena 7.29: v0.1.1 loads, six presets listed,
recalled exactly, drawn as stills). On Windows v0.1.0 ran in Arena on software rendering, 8/9
on the fleet gate; v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture.

Read `AGENTS.md` before changing the encoder, the decoder, the transmission or the cell
geometry.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Universal (what ships): `cmake -B build-universal -DCMAKE_BUILD_TYPE=Release`
- Build: `cmake --build build --parallel`
- Install into Arena: `cmake --install build` — **not run from a session**, it writes
  into `~/Documents/Resolume Arena/Extra Effects`
- Render a frame offline: `./build/txtest --out /tmp/f.png --size 1920x1080`
- Set anything by name: `--set "Separated=1" --set "Rows per Field=2" --set "Grid Fit=1"`
  (0..1 for sliders and booleans, the real integer for integers, the element index for
  options: Error Space 0 RGB, 1 Luma Weighted; Grid Fit 0 4:3, 1 Fill)
- List parameters, kinds, defaults and ranges: `./build/txtest --list`
- Other sources: `--source flat --level 4` (a palette colour), `--source white`
- The exact GLSL the plugin compiles: `./build/txtest --dump-shaders DIR`
- Footage through the real plugin — **`--pipe`**, raw RGBA frames in, raw RGBA frames
  out, with `--size WxH`, `--fps N` (frame n is clocked at n / fps) and an optional
  `--script` of `frame Parameter Name value` cues, linearly interpolated between cues;
  a cue naming no parameter is refused with exit 2, a partial frame at the end of stdin
  ends the stream cleanly, a failed render or a closed stdout exits 1 (SIGPIPE is
  ignored, so `| head -c 1` gives 1, not 141):
  `ffmpeg … -f rawvideo -pix_fmt rgba - | ./build/txtest --pipe --size 1920x1080 [--script cues.txt] | ffmpeg …`

## Verify
- Everything: `tools/verify.sh` (fresh universal build + glslc + `--optimal` + ten checks
  at 320x180 AND 1280x720 (gap palette separated carriage parity readback rewind clock
  glstate negative; six before v0.1.1) + --pipe + construct + repeat + two sweeps + the
  bundle + oxbow + the Arena presets, ~2 min; ends "all checks passed")
- The row programme equals an exhaustive search, exactly (no GL): `./build/txtest --optimal`
- One background cell per colour change, two per background change: `./build/txtest --gap`
- Eight colours, every sixel uniform: `./build/txtest --palette`
- The separated gutter is the SAA5050's: `./build/txtest --separated`
- Row r shows the frame of the field that carried it, through a resize: `./build/txtest --carriage`
- One bit blanks a cell, two bits change it, none moves a row: `./build/txtest --parity`
- Resolume's habits (v0.1.1), each failing on v0.1.0's code unless noted:
  - `--readback`: a draw that sends no field (a repeat draw of an instant, a frame inside
    a field already sent, Freeze) reads nothing back, and an unchanged row isn't
    re-encoded; counted with `ReadbacksForTest` / `RowsEncodedForTest` (33, 0, 24; v0.1.0
    120, 60, 936)
  - `--rewind`: a clock back by more than 4 fields brings the page in again (24/24; v0.1.0
    0), a smaller step back waits
  - `--clock`: ms host, unit voted, steady clock injected with `SetWallClockForTest`; the
    page on the host's field from frame 6 (passed on v0.1.0 too; a regression)
  - `--glstate`: a dirtied host state through InitGL and every draw comes back as it was,
    and none of it reaches the passes (v0.1.0: 11 items, every frame failing with pixel
    buffers bound)
  - `--construct`: the process's FIRST constructor under 1 ms and no log folder; run it
    alone or first (`main()` moves it to the front). Makes a `TELETEXT_LOG_DIR` with a
    quote in its name unless one is set
  - `--repeat N` (any mode): every frame drawn N times at one SetTime, as Resolume does;
    verify.sh's repeat step compares `--frames 40 --repeat 3` with `--repeat 1`, byte for
    byte
- The checks can fail: `./build/txtest --negative`; one perturbation verbosely:
  `./build/txtest --perturb BITS --gap` (bits in `Codes.h`)
- Every check takes `--size WxH`; CI runs them at 320x180
- No dead controls: `python3 tools/sweep.py` (`--size WxH`, `--jobs N`)
- Render cost: `./build/txtest --bench` (best of three; the GPU here is shared; takes
  `--repeat N`). Not the source upload: it's uploaded once and cycled by handle
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout)
- What a host sees: `~/Projects/resolume/oxbow/build/oxbow probe build-universal/Teletext.bundle`
- The browser demo's shaders are the plugin's, character for character: `python3 demo/tools/check_shaders.py`
  (in verify.sh). The demo's CPU half (`demo/plugin.js`) is a hand port; only a reader checks it.
- Deploy the demo: `cf-run npx wrangler deploy` from the repo root (a push to main also deploys it);
  verify by content: `curl -s 'https://teletext-demo.stoatworks-labs.com/?cb=1' | grep -o '<title>[^<]*'`

## Arena presets
- SW Teletext (`presets/arena/Video Effects/SW Teletext/`) has six, all Arena-only (there
  is no Preset control): Clean Broadcast, The Gap Laid Bare, Slow Tear, Bad Reception,
  Separated Grid, Live Luma Mosaic. Ledger `TX01` (`arena_presets_embed(teletext_core … TX01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both:
  the build only embeds the XML. Choices are by option NAME, looked up in
  `presets/arena-schema.json`.
- `keep`: Grid Fit, Page Number, Freeze, Show Codes, Mix, Opacity. The About block is
  never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a running
  Arena; redo it when a control changes. `check` and `shots` need Arena restarted on the
  new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the kit's
  `sync.sh`; edit the master. The constructor calls `installBundled`, which writes only
  inside Arena/Avenue, once per process, and never deletes: keep preset names stable once
  shipped.

## Notes
- **The decoder is the reference.** `Decoder.cpp` is the receiver's half of the
  standard; the encoder is judged by what the decoder makes of its bytes
  (`encoder::RealisedCost`), the harness's exhaustive search drives the decoder step by
  step, and the render pass draws exactly the cells the decoder produces.
- **The encoder runs on the CPU**, from an 80x72 read-back of the cells pass. The
  Viterbi programme is exact integer arithmetic and the harness proves it against an
  exhaustive search; that is not a shader. Cost: about 0.07 ms a row with Hold
  on, 0.03 ms with it off.
- **The cells pass and the read-back run only on a draw that sends a field** (from
  v0.1.1): `transmits = !frozen && page.Carries( field )`. Not on Resolume's repeat
  draws, a frame inside a field already sent, or under Freeze.
- **`RowCache`**: a row whose 40 x 6 means are bit-identical and whose encoder settings
  (Error Space, Hold, Allow Background, Separated, perturb) match is not re-encoded. A new
  setting the encoder reads must go in the key.
- **A clock back by more than `kMaxFieldsPerFrame` (4) fields is a jump** (`Page::Carries`);
  a smaller step back waits. Before v0.1.1 any step back froze the page until the clock
  caught up.
- **`HostGLState` (`GLState.h`)** wraps InitGL and ProcessOpenGL: the host's state saved
  on entry and restored on every return (viewport, clear colour, blend/depth/scissor/cull,
  program, VAO, array buffer, pack/unpack buffers, draw/read framebuffers, pack/unpack
  alignment and row length, active unit, units 0-3), and blend, depth, scissor, cull off
  and no pixel buffer bound for the passes. Nested `ffglex::Scoped*` texture bindings
  undo in the wrong order when they interleave (the font was left on unit 1, the cells
  on unit 2), and **a host's bound pixel pack/unpack buffer makes a read-back or an
  allocation fail**. `--glstate` dirties all of it first.
- **Never call `diag::init` from the constructor** (Arena 7.29 constructs the next
  instance while it deinitialises the last on another thread): InitGL calls it, and the
  folder is made with mkdir(2), never a shell. The one exception is the preset
  installer's logger, which calls `diag::init` itself.
- **Swapping old code in to compare:** macOS make compares timestamps to the second, so
  delete the `.o` files rather than relying on `touch`.
- **Every row starts alphanumeric, white on black**, so column 0 of any row with a
  mosaic in it is a control code. That is the standard, not a bug.
- **With backgrounds allowed the encoder is cleverer than the spec's claims**: a solid
  colour boundary costs no black cell (New Background, colour, New Background), and a
  white frame is spaces on a white background. `--gap` A and `--separated` run with
  Allow Background off for that reason; `--gap` C measures the free boundary.
- **Errors are measured on the sRGB encoding of the linear mean**, in RGB or luma
  weighted. In linear light a mid green rounds to black.
- **Hold Mosaics is approximate and bounded**: the programme runs with and without it,
  both are realised through the decoder, the cheaper is kept.
- **Nothing absolute crosses into GLSL.** The field index is `floor( t x 50 + 1e-6 )`
  in double; the header clock is the same seconds.
- **The page memory is 24 x 40 bytes on the CPU** and is never reallocated, so a resize
  cannot clear it; `--carriage` resizes halfway.
- **`Perturb` bits are test hooks**, always 0 in the plugin; they exist so `--negative`
  can prove the checks fail.
- **Parameter names must be unique** — `--set` and the sweep find them by name.
- `SetParamInfo` clamps a STANDARD default into 0..1 before `SetParamRange` can widen
  it, so Rows per Field and Page Number are `FF_TYPE_INTEGER`, which is exempt. Options
  are mapped by index in `Controls.cpp`; an option's range reads back 0..1.
- Override `SetTextParameter` to return FF_SUCCESS for the About block, or no host can
  instantiate the plugin at all.
- `teletext_core` is an OBJECT library, not STATIC — the plugin registers itself from a
  file-scope constructor nothing references by name.
- `FFGLScopedFBOBinding.h` is not in the umbrella header; include `<ffglex/FFGLScopedFBOBinding.h>`.
- macOS build must be universal. Verify with `lipo`, never the build log.
- FFGL id is `TX01`, display name `SW Teletext`.

## Not done yet
- **In Resolume on macOS, only driven through REST**: v0.1.1 loaded in Arena 7.29, all
  six presets listed and recalled exactly (`arena_presets.py check`) and drawn as stills
  (`shots`), never checked moving. Everything else is measured offline on macOS, plus an
  `oxbow` load. On Windows the v0.1.0 DLL ran in Arena 7.27.1 on win-lab (software
  rendering): 8/9 on the fleet gate, Rows per Field and Freeze unprovable on a still.
  v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture.
- Seen on the synthetic card and, through `--pipe`, on Resolume's demo clips (the video).
- No OpenFX port, no Preset control (the six presets are Arena-only).
- The demo (`demo/plugin.js`) has v0.1.1's clock-back jump, read-back skip and row cache;
  not `HostGLState`, the constructor change or the presets.
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` are GENERATED by the backend's sync scripts;
  do not hand-edit them.

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside Resolume).
The folder and file are made on the first line logged (InitGL's), never by the
constructor; `TELETEXT_LOG_DIR` overrides the folder.

    ~/Library/Logs/teletext/teletext.YYYY-MM-DD.log        (macOS)
    %LOCALAPPDATA%\teletext\logs\teletext.YYYY-MM-DD.log   (Windows)
