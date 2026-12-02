# cpp2lua bindings battle

How much does a C++ ↔ Lua binding library cost on the simplest round trip?
Each library registers a C++ function `int simple_math(int)` with Lua, and
C++ then calls it back *through Lua* with the library's own call API:

    C++ --(binding call)--> Lua --(binding thunk)--> simple_math(42)

One call per benchmark iteration. Two variants per library:

- **cached** — look `simple_math` up once, keep the library's function handle, call it.
- **lookup** — fetch the global from Lua on every call (the "misused" style).

Updated November 2026: latest releases of every library, Lua 5.4.9 and 5.5.1,
CMake + Google Benchmark instead of premake/Visual Studio 2015 + nonius.
The 2015 results are kept in [results/2015](results/2015).

## Results

Apple M5 (MacBook Air), macOS 27, Apple clang 21, `-O3` Release, Google
Benchmark v1.10.0, median CPU time of 10 repetitions (± standard deviation).
Lower is better. Full output: [results/](results/).

![Lua 5.4.9](results/lua-5.4.9.svg)

### Lua 5.4.9 (all libraries)

| binding | cached ns/call | lookup ns/call | cached vs plain C |
|---|---:|---:|---:|
| plain_c | 11.5 ± 0.0 | 13.0 ± 0.2 | 1.00x |
| plain_c_unchecked | – | 13.0 ± 0.2 | – |
| sol2 | 14.1 ± 0.7 | 36.2 ± 1.2 | 1.22x |
| plain_c_pcall | 16.2 ± 0.1 | – | 1.41x |
| lua-intf | 18.2 ± 0.2 | 38.9 ± 0.5 | 1.58x |
| kaguya | 19.6 ± 0.1 | 26.6 ± 0.2 | 1.70x |
| sol2_protected | 19.7 ± 0.3 | – | 1.71x |
| luabind-deboostified | 20.9 ± 0.1 | 24.4 ± 0.2 | 1.81x |
| luabind-bagobor | 21.0 ± 0.2 | 24.9 ± 0.2 | 1.82x |
| luabind-bagobor-exc | 21.2 ± 0.2 | 25.1 ± 0.2 | 1.83x |
| selene | 22.5 ± 0.3 | 151.0 ± 2.2 | 1.95x |
| luawrapper | 24.0 ± 0.0 | 83.4 ± 3.9 | 2.08x |
| luabridge3 | 26.4 ± 0.8 | 48.8 ± 0.4 | 2.29x |
| luabridge2 | 35.3 ± 1.6 | 54.4 ± 3.1 | 3.06x |

![Lua 5.5.1](results/lua-5.5.1.svg)

### Lua 5.5.1 (libraries that build against it unchanged)

| binding | cached ns/call | lookup ns/call | cached vs plain C |
|---|---:|---:|---:|
| plain_c | 10.9 ± 0.3 | 15.2 ± 0.1 | 1.00x |
| plain_c_unchecked | – | 15.6 ± 0.3 | – |
| plain_c_pcall | 15.7 ± 0.8 | – | 1.45x |
| luabind-deboostified | 19.9 ± 1.3 | 22.8 ± 2.5 | 1.84x |
| luabind-bagobor | 20.0 ± 0.3 | 22.4 ± 0.9 | 1.85x |
| luabind-bagobor-exc | 20.6 ± 0.1 | 22.2 ± 0.7 | 1.90x |
| selene | 21.0 ± 0.6 | 155.3 ± 10.5 | 1.93x |
| luawrapper | 23.5 ± 1.6 | 84.6 ± 1.6 | 2.16x |
| luabridge3 | 27.6 ± 0.5 | 56.5 ± 1.5 | 2.54x |
| luabridge2 | 37.3 ± 1.1 | 56.9 ± 3.2 | 3.44x |

### Reading the numbers

- **Protected vs unprotected calls.** Every library except sol2 calls through
  `lua_pcall` (errors become C++ exceptions or result objects). sol2's default
  `sol::function` is `unsafe_function` (`lua_call`), so compare it with
  `plain_c`, and everything else, including `sol2_protected`, with
  `plain_c_pcall`. Several libraries also push a message handler per call
  (LuaBridge 3, lua-intf, Selene), which costs a few ns more.
- **Lookup cost** is mostly the library creating and releasing a reference to
  the function on each call (a registry ref, a `std::function` wrapper, a proxy
  object), not the Lua global lookup itself: `plain_c` lookup costs only
  1.5–4.5 ns more than cached. Selene and luawrapper are expensive here.
- The 2015 conclusion still holds: with a cached handle, the overhead over hand-written
  C API code is small (1.2–3.5x a ~11 ns raw call); how a library is used matters
  more than which one you pick.
- Each library runs in its own executable (LuaBridge 2 and 3 share class
  names, so linking them together would be an ODR violation).
- **bagobor's luabind fork** costs the same as upstream luabind-deboostified
  (within 0.5 ns), and its error mode makes no difference on a call that
  succeeds: `luabind-bagobor` (errors through callbacks, the fork's default) and
  `luabind-bagobor-exc` (C++ exceptions) are within 0.6 ns of each other.
- The machine was not otherwise idle (a browser and system daemons were running);
  the benchmarks are single-threaded on a 10-core CPU. Absolute times move
  between runs (this run is ~14% faster across the board than the first 2026
  run), but the ratios to `plain_c` stayed within about 0.1x.

## Libraries

| library | version used | Lua 5.5 | notes |
|---|---|---|---|
| plain Lua C API | Lua 5.4.9 / 5.5.1 (lua.org) | yes | baselines: `plain_c` (`lua_call`), `plain_c_pcall`, `plain_c_unchecked` |
| [sol2](https://github.com/ThePhD/sol2) | v3.5.0 | no — `#error unsupported Lua version` | replaces the 2015 `sol` v1.1 and `sol_devel` entries |
| [LuaBridge3](https://github.com/kunitoki/LuaBridge3) | 3.0-rc16 | yes | new |
| [LuaBridge](https://github.com/vinniefalco/LuaBridge) | 2.10 | yes | new |
| [kaguya](https://github.com/satoren/kaguya) | main @ cf0451a (2026-08) | no — `LUA_GCSETPAUSE` removed | new |
| [lua-intf](https://github.com/SteveKChiu/lua-intf) | master @ 1e32fe0 (2021-12) | no — `lua_newstate` signature | |
| [Selene](https://github.com/jeremyong/Selene) | master @ 5cde61c (2019-04) | yes | unmaintained |
| [luabind-deboostified](https://github.com/Wohlhabend-Networks/luabind-deboostified) | master @ bd79e39 (2024-08) | yes | [one-line patch](patches/luabind-deboostified-lua54-resume.patch) for Lua 5.4's `lua_resume` (coroutine code, not on the benchmarked path) |
| [luabind-deboostified, bagobor fork](https://github.com/bagobor/luabind-deboostified) | master @ 48ace94 (2026-11) | yes | C++17, Lua 5.1–5.5 + LuaJIT; errors go to callbacks by default (`luabind-bagobor`), `luabind-bagobor-exc` is the same code built with `LUABIND_USE_EXCEPTIONS` like upstream |
| [luawrapper](https://github.com/tomaka/luawrapper) | master @ 73a345f (2015-12) | yes | needs Boost headers; unmaintained |

Dropped since 2015: luacxx, LuaState and luapath (no direct function call API,
already excluded then), lua-api-pp (did not build then; unmaintained), and the
vendored LuaJIT 2.0.4 (it was never wired into a benchmark).

Sources are fetched by CMake (`FetchContent`) at the pinned versions above;
there are no submodules any more.

## Running

Needs CMake ≥ 3.24, Ninja, a C++17 compiler, Python 3, and Boost headers for
luawrapper (`brew install boost`; without Boost luawrapper is skipped).

```bash
python3 run_benchmarks.py --build
```

This configures `.build/lua-5.4.9` and `.build/lua-5.5.1`, builds one
`bench_<library>` executable per library in each, runs them all and rewrites
`results/` (merged JSON, SVG charts, `RESULTS.md`). Options:
`--lua 5.4.9` to run one Lua version, `--repetitions N`, `--min-time SECONDS`.
A single library can be run directly, e.g.
`.build/lua-5.4.9/bin/bench_sol2` (any Google Benchmark flag works).
Individual libraries can be switched off with `-DWITH_<NAME>=OFF`.

Adding a library: copy one of `bechmark/tests/symmetrical_c2lua2c/*.cpp`, register
`<name>/cached` and `<name>/lookup` with `reg()`, and add an
`add_binding(...)` line to `CMakeLists.txt`.
