#pragma once
#include <chrono>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>

namespace anyclick {

enum class LogLevel { Trace, Debug, Info, Warn, Error };

class Logger {
 public:
  static Logger& get() {
    static Logger instance;
    return instance;
  }

  void setLevel(LogLevel level) { minimumLevel = level; }

  void log(LogLevel level, const std::string& message) {
    if (level < minimumLevel) return;
    std::lock_guard<std::mutex> lock(writeMutex);
    std::ostringstream oss;
    oss << timestampNow() << " [" << levelToString(level) << "] " << message << '\n';
    std::cerr << oss.str();
  }

 private:
  Logger() = default;
  std::mutex writeMutex;
  LogLevel minimumLevel = LogLevel::Info;

  static std::string levelToString(LogLevel level) {
    switch (level) {
      case LogLevel::Trace: return "TRACE";
      case LogLevel::Debug: return "DEBUG";
      case LogLevel::Info:  return "INFO";
      case LogLevel::Warn:  return "WARN";
      case LogLevel::Error: return "ERROR";
    }
    return "INFO";
  }

  static std::string timestampNow() {
    using clock = std::chrono::system_clock;
    auto now = clock::now();
    auto t = clock::to_time_t(now);
    auto tm = *std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
  }
};

}  // namespace anyclick


