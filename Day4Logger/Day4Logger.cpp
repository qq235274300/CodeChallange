// Day4Logger.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include "LoggerMacros.h"

int main()
{
	using namespace Chili;

	Logger::SetLogLevel(LogLevel::Info);
	std::string value2 = "6677";
	LOG_INFO("Hello ", 123, value2);
	LOG_INFO("Hello ", 123);
	LOG_WARN("This is warning");
	LOG_ERROR("Something wrong!");

	std::cout << "\n--- Change Level to WARN ---\n";

	Logger::SetLogLevel(LogLevel::Warn);

	LOG_INFO("This should NOT show");
	LOG_WARN("Still visible");
	LOG_ERROR("Still visible");
}


