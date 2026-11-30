#include "benchmark_core.h"

#include <luabind/luabind.hpp>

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

			reg("luabind-deboostified", "lookup", [L] {
				return luabind::call_function<int>(L, "simple_math", benchmark_core::ARG);
			});
			reg("luabind-deboostified", "cached", [this] {
				return luabind::call_function<int>(cached_fn, benchmark_core::ARG);
			});
		}
	} _benchmark;
}
