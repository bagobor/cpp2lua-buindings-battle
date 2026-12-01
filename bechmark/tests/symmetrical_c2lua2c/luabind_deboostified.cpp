#include "benchmark_core.h"

#include <luabind/luabind.hpp>

// The same source benchmarks upstream luabind-deboostified and bagobor's fork
// (in both of the fork's error modes); CMake sets the name per executable.
#ifndef LUABIND_BENCH_NAME
#define LUABIND_BENCH_NAME "luabind-deboostified"
#endif

namespace luabind_deboostified_benchmark {

	struct benchmark : benchmark_core::base_benchmark {
		luabind::object cached_fn;

		benchmark() {
			lua_State* L = lua_state;
			luabind::open(L);
			luabind::module(L)[
				luabind::def("simple_math", &benchmark_core::simple_math)
			];
			cached_fn = luabind::globals(L)["simple_math"];

			reg(LUABIND_BENCH_NAME, "lookup", [L] {
				return luabind::call_function<int>(L, "simple_math", benchmark_core::ARG);
			});
			reg(LUABIND_BENCH_NAME, "cached", [this] {
				return luabind::call_function<int>(cached_fn, benchmark_core::ARG);
			});
		}
	} _benchmark;
}
