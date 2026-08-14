#include "benchmark_core.h"

namespace plain_c_benchmark {

	static int lua_simple_math(lua_State* L) {
		int n = (int)lua_tonumber(L, 1);
		lua_pushnumber(L, benchmark_core::simple_math(n));
		return 1;
	}

	struct benchmark : public benchmark_core::base_bechmark {
		benchmark() {
			auto L = lua_state;

			lua_pushcfunction(L, lua_simple_math);
			lua_setglobal(L, "simple_math");

			reg(nonius::benchmark("plain_c", [L] {
				int result = 0;
				static size_t iteration_index = 1;
				for (size_t i = 0, end = NUM_ITERATIONS*iteration_index; i < end; ++i) {
					lua_getglobal(L, "simple_math");
					lua_pushnumber(L, 42);
					lua_call(L, 1, 1);
					result += (int)lua_tonumber(L, -1);
					lua_pop(L, 1);
				}
				++iteration_index;
				return result;
			}));

			reg(nonius::benchmark("plain_c_cached", [L] {
				int result = 0;
				static size_t iteration_index = 1;
				lua_getglobal(L, "simple_math");
				for (size_t i = 0, end = NUM_ITERATIONS*iteration_index; i < end; ++i) {
					lua_pushvalue(L, -1);
					lua_pushnumber(L, 42);
					lua_call(L, 1, 1);
					result += (int)lua_tonumber(L, -1);
					lua_pop(L, 1);
				}
				++iteration_index;
				lua_pop(L, 1);
				return result;
			}));
		}
	} _benchmark;
}
