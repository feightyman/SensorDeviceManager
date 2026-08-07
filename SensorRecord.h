#pragma once
#include <string>
struct SensorRecord
{
	int deviceId{};
	double value{};
	std::string timestamp;	// 时间戳 YYYY-MM-DD HH:MM:SS
};
