#pragma once
#include <iostream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <utility>
namespace Chili
{
	enum class LogLevel
	{
		Info = 0,
		Warn,
		Error,
		Off
	};

	class Logger
	{
	public:
		
		static void SetLogLevel(LogLevel _level)
		{
			Get().loglevel = _level;
		}

		template<typename... Args>
		static void Info(Args&&... args)
		{
			Log(LogLevel::Info, std::forward<Args>(args)...);
		}

		template<typename... Args>
		static void Warn(Args&&... args)
		{
			Log(LogLevel::Warn, std::forward<Args>(args)...);
		}

		template<typename... Args>
		static void Error(Args&&... args)
		{
			Log(LogLevel::Error, std::forward<Args>(args)...);
		}


		template<typename... Args>
		static void Log(LogLevel loglevel,Args&&... args)
		{
			if (loglevel < Get().loglevel)
			{
				return;
			}

			std::ostringstream oss;
			((oss << args << " "), ...);
			
			std::cout
				<< "[" << GetTimeString() << "]"
				<< "[" << LevelToString(loglevel) << "]"
				<< oss.str()
				<< std::endl;
		}

	private:
		static Logger& Get()
		{
			static Logger instance;
			return instance;
		}

		static std::string LevelToString(LogLevel loglevel)
		{
			switch (loglevel)
			{
			case Chili::LogLevel::Info:
				return "Info";
				break;
			case Chili::LogLevel::Warn:
				return "Warn";
				break;
			case Chili::LogLevel::Error:
				return "Error";
				break;
			case Chili::LogLevel::Off:
				return "Off";
				break;
			default:
				return "Unknow";
				break;
			}
		}
		
		static std::string GetTimeString()
		{
			std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
			auto time = std::chrono::system_clock::to_time_t(now);

			std::tm tm{};
			
#ifdef  _WIN32
			localtime_s(&tm, &time);
#else
			localtime_r(&time, &tm);
#endif 			
			std::ostringstream oss;
			oss << std::put_time(&tm, "%H:%M:%S");
			return oss.str();
		}
		 

	private:
		LogLevel loglevel = LogLevel::Info;
	};


}