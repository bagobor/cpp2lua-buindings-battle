#include "benchmark_core.h"

#include <selene.h>

#include <optional>

namespace selene_benchmark {

	struct benchmark : benchmark_core::base_benchmark {
		sel::State sel_state;
		std::optional<sel::function<int(int)>> cached_fn; // not default-constructible

		benchmark() : sel_state(lua_state) {
			sel_state["simple_math"] = &benchmark_core::simple_math;
			cached_fn.emplace(sel_state["simple_math"]);

			reg("selene", "lookup", [this] {
				return (int)sel_state["simple_math"](benchmark_core::ARG);
			});
			reg("selene", "cached", [this] {
				return (*cached_fn)(benchmark_core::ARG);
			});
		}
	} _benchmark;
}
