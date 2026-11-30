// Compile-time check: the public header must work in a translation unit that
// included <windows.h> first WITHOUT NOMINMAX / WIN32_LEAN_AND_MEAN, as host
// projects and precompiled headers often do (min/max are macros here).
////////////////////////////////////////////////////////////////////////////////////////////////////
// Windows Headers
#include <windows.h>
////////////////////////////////////////////////////////////////////////////////////////////////////

#if defined(_MSC_VER)
#if !defined(max) || !defined(min)
#error "Expected the Windows SDK min/max macros to be active here"
#endif
#else
// MinGW does not define them in C++, and libstdc++ (unlike MSVC's STL) is not
// macro-safe itself: include the standard headers first, then define the
// SDK's macros, so that only PeriodicCaller.hpp's own code is put to the test.
#include <array>
#include <bit>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <exception>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <version>
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

#include <periodic_caller/PeriodicCaller.hpp>

namespace pc = periodic_caller;
using namespace std::chrono_literals;

static_assert(pc::hz(60) == pc::Period::from_ratio(1'000'000'000, 60));
static_assert(pc::Period(5ms).approx() == 5ms);

// Referenced from tests.cpp so the TU is linked and the API is exercised.
std::uint64_t windows_macros_smoke() {
    pc::PeriodicCaller caller;
    const auto id = caller.add(pc::hz(1000), [] {});
    caller.remove_and_wait(id);
    return id;
}
