#pragma once

// Shared pieces of the benchmark: the Lua C API, the Google Benchmark API and
// a small registry that each binding's translation unit adds its cases to.

#include <lua.hpp>
#include <benchmark/benchmark.h>

#include <functional>
#include <string>
#include <vector>

namespace bench {

struct entry {
	std::string name;                         // "<binding>/<variant>"
	std::function<void(benchmark::State&)> fn;
};

inline std::vector<entry>& entries() {
	static std::vector<entry> list;
	return list;
}

inline void add(std::string name, std::function<void(benchmark::State&)> fn) {
	entries().push_back({std::move(name), std::move(fn)});
}

} // namespace bench
