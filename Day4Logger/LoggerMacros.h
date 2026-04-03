#pragma once
#include "Logger.h"

#define LOG_INFO(...)  Chili::Logger::Info("[", __FILE__, ":", __LINE__, "] ", __VA_ARGS__)
#define LOG_WARN(...)  Chili::Logger::Warn("[", __FILE__, ":", __LINE__, "] ", __VA_ARGS__)
#define LOG_ERROR(...) Chili::Logger::Error("[", __FILE__, ":", __LINE__, "] ", __VA_ARGS__)
