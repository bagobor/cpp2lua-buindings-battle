#include "benchmark_core.h"

// Hand-written Lua C API: the baseline every binding is compared against.
namespace plain_c_benchmark {

	int simple_math_checked(lua_State* L) {
		if (lua_gettop(L) != 1) {
			return luaL_error(L, "simple_math: expected 1 argument");
		}
		int value = (int)luaL_checkinteger(L, 1);
		lua_pushinteger(L, benchmark_core::simple_math(value));
		return 1;
	}

	int simple_math_unchecked(lua_State* L) {
		int value = (int)lua_tointeger(L, 1);
		lua_pushinteger(L, benchmark_core::simple_math(value));
		return 1;
	}

	int call_global(lua_State* L, const char* name) {
		lua_getglobal(L, name);
		lua_pushinteger(L, benchmark_core::ARG);
		lua_call(L, 1, 1);
		int rv = (int)lua_tointeger(L, -1);
		lua_pop(L, 1);
		return rv;
	}

	struct benchmark : benchmark_core::base_benchmark {
		benchmark() {
			lua_State* L = lua_state;
			lua_register(L, "simple_math", &simple_math_checked);
			lua_register(L, "simple_math_unchecked", &simple_math_unchecked);

			reg("plain_c", "lookup", [L] { return call_global(L, "simple_math"); });
			reg("plain_c_unchecked", "lookup", [L] { return call_global(L, "simple_math_unchecked"); });

			// Cached: keep the function in the registry and fetch it by index.
			lua_getglobal(L, "simple_math");
			int ref = luaL_ref(L, LUA_REGISTRYINDEX);
			reg("plain_c", "cached", [L, ref] {
				lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
				lua_pushinteger(L, benchmark_core::ARG);
				lua_call(L, 1, 1);
				int rv = (int)lua_tointeger(L, -1);
				lua_pop(L, 1);
				return rv;
			});

			// Protected call: what most bindings do (lua_pcall instead of lua_call).
			reg("plain_c_pcall", "cached", [L, ref] {
				lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
				lua_pushinteger(L, benchmark_core::ARG);
				if (lua_pcall(L, 1, 1, 0) != LUA_OK) {
					lua_pop(L, 1);
					return -1;
				}
				int rv = (int)lua_tointeger(L, -1);
				lua_pop(L, 1);
				return rv;
			});
		}
	} _benchmark;
}
