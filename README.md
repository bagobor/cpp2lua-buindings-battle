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
| plain_c | 13.4 ± 0.3 | 15.1 ± 0.2 | 1.00x |
| plain_c_unchecked | – | 15.3 ± 0.3 | – |
| sol2 | 15.9 ± 0.3 | 41.9 ± 1.1 | 1.18x |
| plain_c_pcall | 18.7 ± 0.3 | – | 1.40x |
| lua-intf | 21.2 ± 0.5 | 45.9 ± 0.9 | 1.58x |
| sol2_protected | 22.3 ± 0.4 | – | 1.66x |
| kaguya | 22.7 ± 0.8 | 31.3 ± 0.7 | 1.70x |
| luabind-deboostified | 24.8 ± 0.4 | 28.1 ± 0.5 | 1.85x |
| selene | 25.6 ± 0.7 | 172.3 ± 3.2 | 1.91x |
| luawrapper | 27.9 ± 1.1 | 98.0 ± 3.6 | 2.08x |
| luabridge3 | 30.6 ± 1.2 | 55.8 ± 1.3 | 2.29x |
| luabridge2 | 42.0 ± 1.1 | 63.3 ± 1.2 | 3.14x |

![Lua 5.5.1](results/lua-5.5.1.svg)

### Lua 5.5.1 (libraries that build against it unchanged)

| binding | cached ns/call | lookup ns/call | cached vs plain C |
|---|---:|---:|---:|
| plain_c | 12.6 ± 0.2 | 17.4 ± 0.4 | 1.00x |
| plain_c_pcall | 18.1 ± 0.2 | – | 1.43x |
| plain_c_unchecked | – | 18.2 ± 0.6 | – |
| luabind-deboostified | 23.0 ± 0.2 | 24.8 ± 0.4 | 1.82x |
| selene | 24.0 ± 0.1 | 175.7 ± 3.7 | 1.90x |
| luawrapper | 27.1 ± 0.7 | 105.3 ± 1.5 | 2.14x |
| luabridge3 | 31.4 ± 0.6 | 61.1 ± 1.6 | 2.49x |
| luabridge2 | 43.4 ± 0.8 | 65.7 ± 0.9 | 3.43x |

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
  2–5 ns more than cached. Selene and luawrapper are expensive here.
- The 2015 conclusion still holds: with a cached handle, the overhead over hand-written
  C API code is small (1.2–3.5x a ~13 ns raw call); how a library is used matters
  more than which one you pick.
- Each library runs in its own executable (LuaBridge 2 and 3 share class
  names, so linking them together would be an ODR violation).
- The machine was not otherwise idle (a browser and system daemons were running);
  the benchmarks are single-threaded on a 10-core CPU and two full runs agreed to
  within about 1 ns.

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
