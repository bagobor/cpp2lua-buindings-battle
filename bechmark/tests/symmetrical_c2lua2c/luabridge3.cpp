#include "benchmark_core.h"

#include <LuaBridge/LuaBridge.h>

namespace luabridge3_benchmark {

	struct benchmark : benchmark_core::base_benchmark {
		luabridge::LuaRef cached_fn;

		benchmark() : cached_fn(lua_state) {
			lua_State* L = lua_state;
			luabridge::getGlobalNamespace(L)
				.addFunction("simple_math", &benchmark_core::simple_math);
			cached_fn = luabridge::getGlobal(L, "simple_math");

			reg("luabridge3", "lookup", [L] {
				return luabridge::getGlobal(L, "simple_math").call<int>(benchmark_core::ARG).value();
			});
			reg("luabridge3", "cached", [this] {
				return cached_fn.call<int>(benchmark_core::ARG).value();
			});
		}
	} _benchmark;
}
