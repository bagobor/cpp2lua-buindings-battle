#include "tests/common.h"

#include <algorithm>

int main(int argc, char** argv) {
	benchmark::AddCustomContext("lua", LUA_RELEASE);
	benchmark::AddCustomContext("case", "cfunction_from_lua: C++ -> Lua -> C++ simple_math(42), one call per iteration");

	auto& list = bench::entries();
	std::sort(list.begin(), list.end(), [](auto& a, auto& b) { return a.name < b.name; });
	for (auto& e : list) {
		benchmark::RegisterBenchmark(e.name, e.fn);
	}

	benchmark::Initialize(&argc, argv);
	if (benchmark::ReportUnrecognizedArguments(argc, argv)) return 1;
	benchmark::RunSpecifiedBenchmarks();
	benchmark::Shutdown();
	return 0;
}
