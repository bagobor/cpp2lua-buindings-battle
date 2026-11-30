#include "benchmark_core.h"

#include <LuaContext.hpp>

namespace luawrapper_benchmark {

	struct benchmark : benchmark_core::base_benchmark {
		LuaContext context;
		std::function<int(int)> cached_fn;

		benchmark() {
			// LuaContext owns its own lua_State; the base one stays unused.
			context.writeVariable("simple_math", &benchmark_core::simple_math);
			cached_fn = context.readVariable<std::function<int(int)>>("simple_math");

			reg("luawrapper", "lookup", [this] {
				return context.readVariable<std::function<int(int)>>("simple_math")(benchmark_core::ARG);
			});
			reg("luawrapper", "cached", [this] {
				return cached_fn(benchmark_core::ARG);
			});
		}
	} _benchmark;
}
