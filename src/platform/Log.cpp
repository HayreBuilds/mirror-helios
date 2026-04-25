#include "helios/platform/Log.hpp"

#include <cstdio>

namespace helios::log {
namespace {
Level g_minLevel = Level::Info;

const char* tag(Level l) {
    switch (l) {
    case Level::Trace: return "TRACE";
    case Level::Info:  return "INFO ";
    case Level::Warn:  return "WARN ";
    case Level::Error: return "ERROR";
    }
    return "?????";
}

// ANSI colors; harmless on terminals that ignore them.
const char* color(Level l) {
    switch (l) {
    case Level::Trace: return "\033[2;37m";  // dim grey
    case Level::Info:  return "\033[0;36m";  // cyan
    case Level::Warn:  return "\033[0;33m";  // yellow
    case Level::Error: return "\033[1;31m";  // bold red
    }
    return "";
}
} // namespace

void setLevel(Level level) { g_minLevel = level; }

void message(Level level, std::string_view msg) {
    if (static_cast<int>(level) < static_cast<int>(g_minLevel)) return;
    std::FILE* out = (level == Level::Error || level == Level::Warn) ? stderr : stdout;
    std::fprintf(out, "%s[helios %s]\033[0m %.*s\n", color(level), tag(level),
                 static_cast<int>(msg.size()), msg.data());
    std::fflush(out);
}

} // namespace helios::log
