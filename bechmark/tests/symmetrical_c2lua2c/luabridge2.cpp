#include "benchmark_core.h"

#include <LuaBridge/LuaBridge.h>

namespace luabridge2_benchmark {

	struct benchmark : benchmark_core::base_benchmark {
		luabridge::LuaRef cached_fn;

		benchmark() : cached_fn(lua_state) {
			lua_State* L = lua_state;
			luabridge::getGlobalNamespace(L)
				.addFunction("simple_math", &benchmark_core::simple_math);
			cached_fn = luabridge::getGlobal(L, "simple_math");

			reg("luabridge2", "lookup", [L] {
				return luabridge::getGlobal(L, "simple_math")(benchmark_core::ARG).cast<int>();
			});
			reg("luabridge2", "cached", [this] {
				return cached_fn(benchmark_core::ARG).cast<int>();
			});
		}
	} _benchmark;
}
