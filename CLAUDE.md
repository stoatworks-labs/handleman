# handleman

A hand-cranked camera and projector — the camera's hand decides when each frame was
exposed and how long its shutter was open, the projector's how long each frame stays on
the screen, with a loop of film between them; the print is orthochromatic or
panchromatic silver, toned or tinted, with grain, weave, scratches, dust and a hair; Run
Out fogs the roll to blank cells — as an FFGL **effect** for Resolume Arena/Avenue.
C++/GLSL, CMake MODULE → universal `.bundle` (macOS) + Windows `.dll`. MIT.

Read `AGENTS.md` before changing a hand, the loop, the curve, the reel or a check's
tolerance.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Universal (what ships): `cmake -B build-universal -DCMAKE_BUILD_TYPE=Release`
- Build: `cmake --build build --parallel`
- Install into Arena: `cmake --install build` — **not run from a session**, it writes
  into `~/Documents/Resolume Arena/Extra Effects`
- Render a frame offline: `./build/hmtest --out /tmp/f.png --size 1920x1080`
  (90 frames of the moving card at a synthetic 60 fps, then the last one;
  `--average` writes the mean of every frame instead)
- Set anything by name: `--set "Crank Rate=0.25" --set "Tone=2" --set "Camera Hand=1"`
  (0..1 for sliders, the element index for options, 1 to press Run Out)
- List parameters, kinds, defaults and ranges: `./build/hmtest --list`
- Other sources: `--source flat --level 0.5`, `--source white`, `--source black`
- The exact GLSL the plugin compiles: `./build/hmtest --dump-shaders DIR`
- Footage through the real shaders — **`--pipe`**, raw RGBA frames in, raw RGBA frames
  out, with `--size WxH`, `--fps N` (frame n is clocked at n / fps) and an optional
  `--script` of `frame Parameter Name value` cues. A slider ramps linearly between cues;
  an option and an integer STEP; an event fires on its cue frame only. A cue naming no
  parameter is refused with exit 2, a partial frame at the end of stdin ends the stream
  cleanly, a failed render or a closed stdout exits 1 (SIGPIPE is ignored, so never 141):
  `ffmpeg -i clip.mov -vf fps=60 -f rawvideo -pix_fmt rgba - | ./build/hmtest --pipe --size 1280x720 [--script cues.txt] | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - out.mov`
  (Resolume's demo clips are 30 fps: `fps=60` shows each twice, as a 60 Hz host does).
  A Run Out at frame 120 and a new roll at frame 480: `printf '120 Run Out 1\n480 Run Out 1\n'`.
- The stocks' weights: `python3 tools/spectral_weights.py` writes `source/Spectral.h`;
  `--check` compares, `--print` shows them. Never edit the header by hand.

## Verify
- Everything: `tools/verify.sh` (fresh universal build + glslc + the reserved-word grep +
  the spectral check + the demo's shaders + --construct + every check at 320x180 AND
  1280x720 AND, all but --hostclock, on the software renderer + the repeat step + --pipe +
  the sweep + the bundle and oxbow + the Arena presets; ~15 min on this Mac, most of it the
  software renderer's --crank and --exposure)
- Resolume's clock, through the plugin's own vote: `./build/hmtest --hostclock` (8 checks:
  SetTime in ms from 88,113,550, undeclared, every instant drawn 3 times with the steady
  clock stated; the vote settles, both cranks and the picture are the declared take's on
  every frame, the switch included, every repeat is its frame's first draw, three draws =
  one; a host clock that never moves runs on the steady clock past 8 repeats)
- The host's GL state handed back: `./build/hmtest --glstate` (3 checks: a dirtied host,
  pixel-unpack buffer bound, through InitGL, 40 draws with a ring growth and a resize, and
  DeInitGL; every item as found, every draw succeeds, the picture a clean context's)
- The constructor: `./build/hmtest --construct` (4 checks, no GL: the process's FIRST
  constructor and the slowest of 50 under 1 ms, no log folder; InitGL's log through a path
  with quotes in it). `main()` runs it before anything else constructs a `Handleman`
- `--repeat N` (any mode) draws every frame N times at one SetTime; `--resolume-clock`
  sends SetTime in ms from 88,113,550, undeclared, the steady clock stated (2 ms between
  repeats). verify.sh's repeat step: crank, flicker, hold and runout at `--repeat 3`, and
  `--pipe --resolume-clock` drawn 3 times = drawn once, byte for byte
- Each hand moves what it should and nothing else; the loop is bounded: `./build/hmtest --crank`
- A frame cranked slowly prints lighter, at the print's gamma: `./build/hmtest --exposure`
- The flicker's spectrum is the shutter's Fourier series: `./build/hmtest --flicker`
- Neutral; the curve's slope; toning scales density; tints multiply; the stocks' weights
  read back from the picture: `./build/hmtest --tone`
- Grain and dust change with the film frame, not the display frame: `./build/hmtest --hold`
- Scratches stay put while the picture moves and weaves: `./build/hmtest --scratch`
- Weave sigma and lag-1 correlation: `./build/hmtest --weave`
- Blank cells, the frame line's height and crawl, the three tails, a new roll: `./build/hmtest --runout`
- The loop of film survives a resize: `./build/hmtest --resize`
- Alpha 1 at Mix 1, the host's own at Mix 0: `./build/hmtest --alpha`
- The checks can fail: `./build/hmtest --negative` (10, on both renderers; --hostclock,
  --glstate and --construct have no Perturb bit, but all three fail on v0.1.0's code); one
  perturbation verbosely: `./build/hmtest --perturb BITS --crank` (bits in `Model.h`)
- Every check takes `--size WxH`; CI runs the quick ones at 320x180
- CI's renderer, on this Mac: `HMTEST_RENDERER=software ./build/hmtest --tone --size 320x180`
  (Apple's software renderer, not repeatable at the last bit; verify.sh runs every check on
  it except --hostclock, which is exact there too but takes about 80 s)
- Each coded frame as the checks read it: `HMTEST_DEBUG=1 ./build/hmtest --exposure 2>&1 | head`
- No name over 16 characters, none duplicated: `./build/hmtest --names`
- No dead controls: `python3 tools/sweep.py` (`--size WxH`, `--jobs N`)
- Render cost and the state held: `./build/hmtest --bench`
- What a host sees: `~/Projects/resolume/oxbow/build/oxbow probe build-universal/Handleman.bundle`
- The demo's shaders and constants are still the plugin's: `python3 demo/tools/check_shaders.py`
  (run it after any edit under `demo/`; it must pass)
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout)

## Arena presets
- SW Handleman (`presets/arena/Video Effects/SW Handleman/`) has six, all Arena-only (there
  is no Preset control): Steady Restoration, Nickelodeon, Blue Night, Lamplit Amber,
  Flicker-Free 60 Hz, Red-blind Black and White. Five are the guide's recipes; Nickelodeon
  steps brightness by up to 42%. Ledger `HM01` (`arena_presets_embed(handleman_core … HM01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both: the
  build only embeds the XML. Choices are by option NAME, looked up in
  `presets/arena-schema.json`.
- `keep`: Framing, Run Out Time, Tail, Mix, Opacity. Run Out is an event and is never
  stored. A control a preset doesn't name goes to its default. The About block is never
  carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a running
  Arena; redo it when a control changes. `check` and `shots` need Arena restarted on the new
  build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the kit's
  `sync.sh`; edit the master. The constructor calls `installBundled`, which writes only
  inside Arena/Avenue, once per process, and never deletes: keep preset names stable once
  shipped.

## Notes
- **The hands, not the look.** `Model.{h,cpp}` is the two cranks, the shutter, the weave,
  the print's marks, the curve and the reel, in double on the CPU. Each crank's phase is
  `F − A w(t)` (the projector also `− (A_c + A_p)` behind), every frequency in cycles per
  frame, so the loop's length in frames does not depend on the crank rate. A wrong hand is
  a fix in `Model.cpp`; a wrong print on screen, in GLSL.
- **Time is the film position, in double.** Both cranks advance by each display frame's
  real seconds; the exposure is the projector's phase over the whole display period; a
  frame on which the host clock did not move reuses the last exposure's length. The shader
  sees weights, offsets and ring layers, never a time.
- **Repeat draws:** Resolume draws every instant 2+ times at one SetTime. `isRepeatDraw`,
  before `nowSeconds()`: a step under `kRepeatSeconds` (0.0005 s; raw units read as seconds
  until the unit is known) moves nothing, not the clock, the vote, a crank, a pull-down or a
  capture, and the last window is drawn again; up to `kMaxRepeats` (8) in a row, past which
  the clock has stopped and draws count again.
- **The frame the unit is settled on restates `lastNow`** on the host's clock
  (`rawWas × clockScale`); otherwise that frame steps across the steady clock and the
  host's (days, in Resolume) into the 0.25 s clamp, four crank frames in one display frame.
- **The harness declares its clock** (`SetClockScaleForTest`), so only `--hostclock` (and
  `--resolume-clock`) test the vote, the switch and repeats on the steady clock.
  `--crank` etc. at `--repeat 3` pass on v0.1.0's code too.
- **`HostGLState` (`GLState.h`)** wraps InitGL, ProcessOpenGL and DeInitGL: the host's
  state saved on entry and restored on every return (framebuffers, viewport, clear colour,
  colour mask, blend/depth/cull/scissor, program, VAO, array buffer, 2D and 2D-array
  bindings on units 0-7, the active unit, the unpack buffer, pixel store), and blend, depth,
  cull and scissor off, no unpack buffer, for the passes. The Scoped helpers inside still
  clear to 0; HostGLState puts the host's back after them. **A host's bound pixel-unpack
  buffer makes `glTexImage3D( …, nullptr )` fail**, so the film ring never allocates and
  every draw fails. `--glstate` dirties all of it first.
- **Never call `diag::init` from the constructor's own code** (it writes the build line):
  InitGL calls it, and the folder is made by mkdir(2), never a shell. But inside
  Arena/Avenue the first constructor's `installBundled` writes the presets and its logger
  opens the log, so the constructor is not disk-free in Resolume; `--construct` checks it
  outside Resolume.
- **The ring is the loop of film.** An RGBA8 texture array, one layer per exposed picture
  (frames exposed on the same display frame share one). It grows to what the hands need
  and never shrinks while it lives; a resize or a deeper ring COPIES every layer. The
  host's 8-bit picture is stored exactly; a 16-bit composition is quantised here.
- **A frame's exposure belongs to the frame.** The camera's speed when it was exposed (and
  the hand's jerk while the shutter was open) is recorded with it; the projector never
  touches it.
- **Grain, dust and fog belong to the film frame; scratches and the hair to the gate.**
- **The reel decides per pull-down.** Fog is a pure function of the frame and the presses;
  the slip, the offset and the tail are a little state machine run once per pull-down in
  order (`Reel::Pull`). The offset wraps at half a frame; a wrap repeats a picture.
- **Output alpha is 1 at Mix 1** (`mix( src.a, 1, Mix )`): the projection paints the
  whole frame. A transparent pixel of the clip prints as black film.
- **`Perturb` bits, `Probe`, the scratch override and the `...ForTest` getters are test
  hooks**, inert in the plugin.
- **Parameter names must be unique** — `--set` and the sweep find them by name.
- `SetParamInfo` clamps a STANDARD default into 0..1 before `SetParamRange` can widen it,
  so every slider is 0..1 and `Controls.cpp` holds the units, with inverses. Options map by
  index; their range reads back 0..1.
- Override `SetTextParameter` to return FF_SUCCESS for the About block, or no host can
  instantiate the plugin at all.
- `handleman_core` is an OBJECT library, not STATIC — the plugin registers itself from a
  file-scope constructor nothing references by name.
- macOS build must be universal. Verify with `lipo`, never the build log.
- GLSL 4.10 reserved words are not identifiers: `patch sample input output filter common
  active half layout flat packed` and the rest of s3.6; `verify.sh` greps the dumped
  shaders for them. MSVC has no `M_PI` (use `model::kPi`), `far`/`near` are macros there,
  and `<cmath>` is included wherever `std::lround` is used.
- FFGL id is `HM01`, display name `SW Handleman`.
- Public at https://github.com/stoatworks-labs/handleman, released v0.1.0 (2026-10-16);
  v0.1.1 next (the Arena presets and the host fixes).
- The shared checkout is `~/Projects/resolume/handleman` (moved from ~/dev at release, so
  the worktree rule applies: work in a worktree). Use `git -C <literal absolute path>`: the
  worktree guard judges a bare `git`, or a `$VAR` path, by the session's directory.

## Not done yet
- **In Resolume on macOS, only driven through REST**: v0.1.1 loaded in Arena 7.29, all six
  presets listed and recalled exactly (`arena_presets.py check`) and drawn as stills
  (`shots`), never checked moving. Everything numeric is measured offline against the real
  plugin class in a headless CGL context, plus an `oxbow` load. On Windows v0.1.0 was gated
  in Arena 7.27.1 on win-lab (software rendering): README Status has the result, and the
  expectation is plugin-bench's `arena/expect/handleman.json`. v0.1.1 on Windows:
  Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).
- No OpenFX port, no Preset control (the six presets are Arena-only).
- Run Out is edge-detected at draw time: a 1 then a 0 arriving between two draws (REST,
  OSC) would probably be missed. Not proven, not fixed.
- `source/StoatworksAbout*.h`, `ATTRIBUTIONS.md`, `.github/FUNDING.yml` and
  `.github/ISSUE_TEMPLATE/` are GENERATED by stoatworks-backend's sync scripts since
  registration (v0.1.0): edit the masters there, never here. `docs/USER-GUIDE.pdf` comes
  from the website's `build_guides.py handleman` (always the slug).

## Browser demo

`demo/` is the page at **handleman-demo.stoatworks-labs.com**, deployed from `wrangler.toml`
(a Worker route over a proxied `AAAA 100::` DNS record, not a custom domain) with
`cf-run npx wrangler deploy` or by any push to main (`.github/workflows/deploy.yml`) — no build
step; what is committed is what is served. `demo/vendor/` is the kit from
`stoatworks-backend/resolume-demo` (its `sync.sh`) and is not a place to edit.
- **A shader or constant change in the plugin: `python3 demo/tools/sync_shaders.py`** (splices
  Shaders.cpp's strings, Shaders.h's layout, Model.h's constants and enums, Model.cpp's hash
  streams, Spectral.h's weights, the Controls lists and Handleman.cpp's ring cap, streams and
  seed into `demo/plugin.js`), then `python3 demo/tools/check_shaders.py` (in verify.sh). Never
  hand-edit the generated block.
- The page's CPU half (Model.cpp's hands, shutter, weave, marks, fog, Reel and tones,
  Controls.cpp's laws, FilmRing's growth, and ProcessOpenGL's clock, cranks, pull-downs,
  camera, frame table and print upload) is a **hand port**; change it by hand with the C++. The
  defaults are hand-copied from `Handleman::Handleman()` too.
- **Crosscheck the port** after changing either side: build `build/hmtest`, serve `demo/`
  (`python3 -m http.server PORT --bind 127.0.0.1 --directory demo`), then
  `node demo/tools/crosscheck/crosscheck.mjs --url http://127.0.0.1:PORT/` (headless Chrome over
  a pipe; `--gl swiftshader` for the software path). It holds the page's controls to
  `hmtest --list`, renders five scenarios frame by frame in the page and through `hmtest --pipe`
  from the same input, wants every channel within 1/255, and needs both negative controls caught.
  Not run by verify.sh (it needs Chrome).
- Verify a deploy **by content**:
  `curl -s 'https://handleman-demo.stoatworks-labs.com/?cb=1' | grep -o '<title>[^<]*'`.

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside Resolume).
The log opens in InitGL (inside Resolume the preset installer may open it first, from the
first constructor, to log its line); the folder is made by mkdir(2).

    ~/Library/Logs/handleman/handleman.YYYY-MM-DD.log        (macOS)
    %LOCALAPPDATA%\handleman\logs\handleman.YYYY-MM-DD.log   (Windows)

Frame 60 (the 60th non-repeat draw) logs the host clock's raw value and the unit the voting
settled on. Neither the restatement at the switch nor the repeat guard logs anything;
`--hostclock` is where to look.
`HANDLEMAN_LOG_DIR` overrides the folder (it was gate's `FILAMENT_LOG_DIR` until v0.1.0).
