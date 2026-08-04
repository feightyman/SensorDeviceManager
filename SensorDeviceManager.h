#pragma once
#include "Device.h"
#include "SensorRecord.h"
#include <map>
#include <vector>
class SensorDeviceManager
{
private:
	std::map<int, Device> m_device;
	std::vector<SensorRecord> m_records;

public:
	void run();
	
private:
	void showMainMenu();
};

