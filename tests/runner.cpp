#include "helios_test.hpp"
#include "helios/platform/Window.hpp"

#include <cstdio>
#include <exception>
#include <memory>

namespace ht {

std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}
int& failCount() {
    static int f = 0;
    return f;
}
void reportFailure(const std::string& where, const std::string& expr) {
    ++failCount();
    std::printf("    [FAIL] %s: %s\n", where.c_str(), expr.c_str());
}
Registrar::Registrar(const char* name, std::function<void()> fn, bool needsGL) {
    registry().push_back({name, std::move(fn), needsGL});
}

} // namespace ht

int main() {
    // Bring up a hidden GL context so GL-dependent tests (scene load) can run. If
    // it fails — truly headless CI with no display/EGL — those tests are skipped,
    // and the pure-math tests still gate the build.
    bool glOk = false;
    std::unique_ptr<helios::Window> win;
    try {
        helios::WindowConfig cfg;
        cfg.visible = false;
        cfg.width = 256;
        cfg.height = 256;
        cfg.samples = 1;
        cfg.title = "helios_tests";
        win = std::make_unique<helios::Window>(cfg);
        glOk = true;
    } catch (const std::exception& e) {
        std::printf("[info] no GL context (%s) — GL tests will be skipped\n", e.what());
    }

    int total = 0, passed = 0, skipped = 0;
    for (auto& tc : ht::registry()) {
        if (tc.needsGL && !glOk) {
            ++skipped;
            std::printf("[SKIP] %s (needs GL)\n", tc.name.c_str());
            continue;
        }
        ++total;
        const int before = ht::failCount();
        std::printf("[RUN ] %s\n", tc.name.c_str());
        try {
            tc.fn();
        } catch (const std::exception& e) {
            ht::reportFailure(tc.name, std::string("threw: ") + e.what());
        }
        if (ht::failCount() == before) {
            ++passed;
            std::printf("[ OK ] %s\n", tc.name.c_str());
        } else {
            std::printf("[FAIL] %s\n", tc.name.c_str());
        }
    }

    std::printf("\n%d/%d tests passed, %d skipped, %d assertion failure(s)\n", passed, total,
                skipped, ht::failCount());
    return ht::failCount() == 0 ? 0 : 1;
}
