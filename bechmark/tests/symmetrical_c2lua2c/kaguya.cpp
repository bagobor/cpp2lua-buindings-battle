#include "benchmark_core.h"

#include <kaguya/kaguya.hpp>

namespace kaguya_benchmark {

	struct benchmark : benchmark_core::base_benchmark {
		kaguya::State state;
		kaguya::LuaFunction cached_fn;

		benchmark() : state(lua_state) {
			state["simple_math"] = kaguya::function(&benchmark_core::simple_math);
			cached_fn = state["simple_math"];

			reg("kaguya", "lookup", [this] {
				return state["simple_math"].call<int>(benchmark_core::ARG);
			});
			reg("kaguya", "cached", [this] {
				return cached_fn.call<int>(benchmark_core::ARG);
			});
		}
	} _benchmark;
}
