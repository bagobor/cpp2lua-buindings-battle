#include "benchmark_core.h"

#include <sol/sol.hpp>

namespace sol2_benchmark {

	struct benchmark : benchmark_core::base_benchmark {
		sol::state_view lua;
		sol::unsafe_function cached_fn;
		sol::protected_function cached_pfn;

		benchmark() : lua(lua_state) {
			lua.set_function("simple_math", &benchmark_core::simple_math);
			cached_fn = lua["simple_math"];
			cached_pfn = lua["simple_math"];

			reg("sol2", "lookup", [this] {
				sol::unsafe_function f = lua["simple_math"];
				return f.call<int>(benchmark_core::ARG);
			});
			reg("sol2", "cached", [this] {
				return cached_fn.call<int>(benchmark_core::ARG);
			});
			reg("sol2_protected", "cached", [this] {
				return cached_pfn.call<int>(benchmark_core::ARG);
			});
		}
	} _benchmark;
}
