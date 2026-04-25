#pragma once
#include <string>
#include <string_view>

// Minimal leveled logging. See docs/05 (Log) and docs/08 coding standards.
namespace helios::log {

enum class Level { Trace, Info, Warn, Error };

// Set the lowest level that is printed (default Info).
void setLevel(Level level);

void message(Level level, std::string_view msg);

inline void trace(std::string_view m) { message(Level::Trace, m); }
inline void info(std::string_view m) { message(Level::Info, m); }
inline void warn(std::string_view m) { message(Level::Warn, m); }
inline void error(std::string_view m) { message(Level::Error, m); }

} // namespace helios::log
