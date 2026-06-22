# mohex on WebAssembly (proof of concept)

This is a proof of concept for embedding mohex in a browser via
WebAssembly (Emscripten), as a client-side opponent for a Hex web app
with no server. It is **not** wired into any web app yet -- this
directory just builds and smoke-tests the WASM module in isolation.

## What works

- mohex compiles and links for `wasm32-unknown-emscripten` with real
  pthreads (mohex's MCTS search spawns a `boost::thread` even at
  `num_threads=1`; see `src/smartgame/SgUctSearch.cpp`).
- `share/`'s ~7MB of pattern-gamma/pattern-match data files are
  preloaded into the module's virtual filesystem and load correctly at
  startup (see `MiscUtil::OpenFile` in `src/util/Misc.cpp`).
- A single HTP command (e.g. `genmove black`) can be driven from
  JavaScript via two exported functions, `mohex_init()` and
  `mohex_command(line)` (see `src/mohex/MoHexWasm.cpp`), instead of
  the blocking stdin/stdout GTP loop `MoHexMain.cpp` normally uses.
- Genmove on 7x7 and 11x11 boards both produce legal moves within a
  1GB Emscripten memory ceiling, given one board size per session (see
  the memory-ceiling comment in `src/mohex/CMakeLists.txt` for what
  that ceiling actually has to cover, and why a smaller, originally
  targeted ceiling didn't fit).
- Berkeley DB (mohex's optional opening-book backend) is stubbed out
  rather than cross-compiled (`src/util/wasm-stubs/`); the book is
  never opened by default, so this only affects the explicit
  `book-open` command, which now fails with a clear error instead of
  needing a real `libdb` for wasm32.

## What's not done

- Not integrated into any web app. The forward path: load the module
  in a Web Worker, add a `coi-serviceworker.js` shim if deploying
  somewhere that can't set COOP/COEP response headers (e.g. GitHub
  Pages), and map the host app's board/move representation to HTP
  coordinates (`genmove`/`play` take points like `a1`, `f7`).
- Live `boardsize` changes within one running session are not
  supported in practice -- each board size's setup cost adds to,
  rather than replaces, the previous size's, and exhausts the memory
  ceiling. A real integration should construct once per game at the
  user's chosen size.
- Real opening books (Berkeley DB `.db` files) cannot be opened in this
  build; only the plain-text cache book is unaffected.

## Building

Requires an activated Emscripten SDK
(`source /path/to/emsdk/emsdk_env.sh`; tested with emsdk's `latest` as
of this writing) and a Boost build for `wasm32-emscripten`. There's no
prebuilt package for this; cross-compile it yourself:

```sh
curl -fsSL -o boost.tar.gz https://archives.boost.io/release/1.86.0/source/boost_1_86_0.tar.gz
tar xzf boost.tar.gz && cd boost_1_86_0
./bootstrap.sh

cat > user-config-emscripten.jam <<'EOF'
using gcc : emscripten : em++ : <archiver>emar <ranlib>emranlib ;
EOF

./b2 --user-config=user-config-emscripten.jam \
    toolset=gcc-emscripten target-os=linux address-model=32 \
    architecture=arm binary-format=elf threading=multi link=static \
    runtime-link=static variant=release \
    --with-thread --with-filesystem --with-program_options \
    --with-date_time --with-system --with-chrono --with-atomic \
    cxxflags="-pthread -sUSE_PTHREADS=1" linkflags="-pthread -sUSE_PTHREADS=1" \
    --prefix=/path/to/boost-wasm-install install
```

(`architecture=arm`/`binary-format=elf` are picked only because b2
needs *some* recognized non-x86 architecture to avoid injecting native
`-m64`/SSE flags `em++` doesn't understand -- the actual target is
wasm32, set entirely by `em++` itself.)

Then configure and build mohex against that prefix:

```sh
mkdir build_wasm && cd build_wasm
emcmake cmake -DBOOST_WASM_ROOT=/path/to/boost-wasm-install ..
emmake make mohex
```

This produces `src/mohex/mohex.js`, `mohex.wasm`, and `mohex.data` in
`build_wasm/`.

## Testing

```sh
node wasm/smoke_test.mjs build_wasm/src/mohex/mohex.js
```

Runs a 7x7 and an 11x11 genmove (each in its own module instance) and
checks both return a legal move. This currently runs under Node
(`-sENVIRONMENT` includes `node` alongside `web,worker` for exactly
this purpose) rather than a real browser, since validating this PoC
didn't require standing up browser tooling -- the underlying mechanism
(`-pthread` real threads, not `-sPROXY_TO_PTHREAD`) is the same one
browsers would use via Web Workers.
