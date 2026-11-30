#pragma once

#include "../common.h"

// The case measured here ("cfunction_from_lua"): a C++ function is registered
// with Lua through the binding, then C++ calls it back *through Lua* with the
// binding's own call API, one call per benchmark iteration:
//
//     C++ --(binding call)--> Lua --(binding thunk)--> simple_math(42)
//
// Each binding has up to two variants:
//   lookup  - fetch the global "simple_math" from Lua on every call
//   cached  - fetch it once, keep the binding's function handle, call that
namespace benchmark_core {

	int simple_math(int value);

	constexpr int ARG = 42;
	constexpr int EXPECTED = 43;

	// Owns one lua_State with the standard libraries opened.
	class base_benchmark {
	protected:
		base_benchmark();
		~base_benchmark();

		// Registers "<binding>/<variant>". `call` performs one call and returns
		// its result; it is checked once before timing starts.
		template <class Call>
		void reg(const std::string& binding, const char* variant, Call call) {
			bench::add(binding + "/" + variant, [call](benchmark::State& state) mutable {
				check(state, call());
				for (auto _ : state) {
					benchmark::DoNotOptimize(call());
				}
			});
		}

		static void check(benchmark::State& state, int result);

		lua_State* lua_state = nullptr;
	};

}
