#include "benchmark_core.h"

// lua-intf uses std::intmax_t without including <cstdint>; libc++ happens to
// pull it in, libstdc++ (GCC) does not.
#include <cstdint>

#define LUAINTF_HEADERS_ONLY 1
#include <LuaIntf/LuaIntf.h>

namespace LuaIntf_benchmark {

	struct benchmark : benchmark_core::base_benchmark {
		LuaIntf::LuaRef cached_fn;

		benchmark() {
			lua_State* L = lua_state;
			LuaIntf::LuaBinding(L)
				.addFunction("simple_math", &benchmark_core::simple_math);
			cached_fn = LuaIntf::LuaRef(L, "simple_math");

			reg("lua-intf", "lookup", [L] {
				LuaIntf::LuaRef f(L, "simple_math");
				return f.call<int>(benchmark_core::ARG);
			});
			reg("lua-intf", "cached", [this] {
				return cached_fn.call<int>(benchmark_core::ARG);
			});
		}
	} _benchmark;
}
