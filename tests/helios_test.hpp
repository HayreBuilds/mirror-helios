#pragma once
// Tiny dependency-free test harness for Helios (Doc 10 §2). A full framework
// (Catch2) can be swapped in later; this keeps the repo lean and CI fast. Tests
// self-register at static-init via the TEST / TEST_GL macros; the runner in
// runner.cpp executes them and returns non-zero on any assertion failure.
#include <cmath>
#include <functional>
#include <string>
#include <vector>

namespace ht {

struct TestCase {
    std::string name;
    std::function<void()> fn;
    bool needsGL; // true → only run when a GL context is available
};

std::vector<TestCase>& registry(); // init-on-first-use (avoids static-init order issues)
int& failCount();                  // total failed assertions this run
void reportFailure(const std::string& where, const std::string& expr);

struct Registrar {
    Registrar(const char* name, std::function<void()> fn, bool needsGL);
};

} // namespace ht

#define HT_UNIQUE2(a, b) a##b
#define HT_UNIQUE(a, b) HT_UNIQUE2(a, b)

#define HT_TEST_IMPL(NAME, NEEDSGL)                                                                 \
    static void NAME();                                                                             \
    static ht::Registrar HT_UNIQUE(reg_, NAME)(#NAME, NAME, NEEDSGL);                               \
    static void NAME()

// A pure (GL-free) test, and a test that needs a live GL context.
#define TEST(NAME) HT_TEST_IMPL(NAME, false)
#define TEST_GL(NAME) HT_TEST_IMPL(NAME, true)

#define CHECK(cond)                                                                                 \
    do {                                                                                            \
        if (!(cond))                                                                                \
            ht::reportFailure(std::string(__FILE__) + ":" + std::to_string(__LINE__), #cond);       \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                                       \
    do {                                                                                            \
        if (std::abs((double)(a) - (double)(b)) > (double)(eps))                                    \
            ht::reportFailure(std::string(__FILE__) + ":" + std::to_string(__LINE__),               \
                              std::string(#a) + " ~= " + #b);                                       \
    } while (0)
