#include "benchmark_core.h"

#include <string>

namespace benchmark_core {

	// Kept out of line (separate translation unit, no LTO) so no binding can
	// fold the call away.
	int simple_math(int value) {
		return value + 1;
	}

	base_benchmark::base_benchmark() {
		lua_state = luaL_newstate();
		luaL_openlibs(lua_state);
	}

	base_benchmark::~base_benchmark() {
		lua_close(lua_state);
	}

	void base_benchmark::check(benchmark::State& state, int result) {
		if (result != EXPECTED) {
			state.SkipWithError(("wrong result: " + std::to_string(result)).c_str());
		}
	}
}
