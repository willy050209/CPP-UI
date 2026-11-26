// filepath: examples/ioc_example/services/ConsoleLogger.cpp
/**
 * @file ConsoleLogger.cpp
 * @brief Implements ConsoleLogger standard output logging behavior.
 *        實作 ConsoleLogger 之終端機日誌輸出邏輯。
 */

#include "ConsoleLogger.hpp"

auto ConsoleLogger::Log(const compat::string_view message) -> void {
    compat::println("[ConsoleLogger] {}", message);
}
