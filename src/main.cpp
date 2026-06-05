#include "helios/app/Application.hpp"
#include "helios/platform/Log.hpp"

#include <cstring>
#include <exception>
#include <string>

// Helios — Real-Time Solar System Simulation.
// Entry point: parse a few CLI flags (Doc 07 §6), build the app, run the loop.
int main(int argc, char** argv) {
    helios::AppConfig cfg;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto next = [&](int& out) {
            if (i + 1 < argc) out = std::atoi(argv[++i]);
        };
        if (arg == "--width") {
            next(cfg.window.width);
        } else if (arg == "--height") {
            next(cfg.window.height);
        } else if (arg == "--vsync") {
            int v = 1;
            next(v);
            cfg.window.vsync = v != 0;
        } else if (arg == "--no-msaa") {
            cfg.window.samples = 1;
        } else if (arg == "--frames") {
            next(cfg.maxFrames);
        } else if (arg == "--screenshot") {
            if (i + 1 < argc) cfg.screenshotPath = argv[++i];
        } else if (arg == "--scene") {
            if (i + 1 < argc) cfg.scenePath = argv[++i];
        } else if (arg == "--focus") {
            if (i + 1 < argc) cfg.focusName = argv[++i];
        } else if (arg == "--record") {
            if (i + 1 < argc) cfg.recordDir = argv[++i];
        } else if (arg == "--record-fps") {
            next(cfg.recordFps);
        } else if (arg == "--demo") {
            cfg.demo = true; // choreographed showcase tour (pairs with --record)
        } else if (arg == "--low") {
            cfg.lowDetail = true; // 1K asset path for weak GPUs (NFR-06)
        } else if (arg == "--hidden") {
            cfg.window.visible = false; // headless smoke test / CI
        } else if (arg == "--help" || arg == "-h") {
            helios::log::info("Usage: helios [--width N] [--height N] [--vsync 0|1] [--no-msaa] "
                              "[--frames N] [--screenshot FILE.ppm] [--scene FILE.json] "
                              "[--focus NAME] [--demo] [--record DIR] [--record-fps N] "
                              "[--low] [--hidden]");
            return 0;
        }
    }

    try {
        helios::Application app(cfg);
        return app.run();
    } catch (const std::exception& e) {
        helios::log::error(std::string("Fatal: ") + e.what());
        return 1;
    }
}
