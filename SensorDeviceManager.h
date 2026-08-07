#pragma once
#include "Device.h"
#include "SensorRecord.h"
#include <map>
#include <vector>
#include <string>

class SensorDeviceManager
{
private:
	std::map<int, Device> m_devices;
	std::vector<SensorRecord> m_records;

public:
	void run();

private:
	// 显示菜单
	void showMainMenu() const;
	void showDeviceMenu() const;
	void showRecordMenu() const;

	// 处理输入选项
	bool readMenuChoice(int minChoice, int maxChoice, int& choice) const;
	bool readDouble(double& value) const;

	
	// 管理设备
	void runDeviceMenu();
	void addDevice();
	void showAllDevices() const;
	void findDevice() const;
	void modifyDevice();
	void deleteDevice();
	void changeDeviceStatus();

	// 获得当前时间戳
	std::string getCurrentTimestamp() const;

	// 传感器数据管理
	void runRecordMenu();
	void addSensorRecord();
	void showAllRecords() const;
	void findRecordsByDevice() const;
	void showLatestRecord() const;
};

