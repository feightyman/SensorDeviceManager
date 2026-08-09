#pragma once
#include "Device.h"
#include "SensorRecord.h"
#include <map>
#include <vector>
#include <string>

class SensorDeviceManager
{
private:
	// 初始化成功标志
	bool m_initialized = false;
	std::map<int, Device> m_devices;
	std::vector<SensorRecord> m_records;

public:
	SensorDeviceManager();
	void run();

private:
	

	// 显示菜单
	void showMainMenu() const;
	void showDeviceMenu() const;
	void showRecordMenu() const;

	// 处理输入选项
	bool readMenuChoice(int minChoice, int maxChoice, int& choice) const;
	bool readDouble(double& value) const;
	bool inputString(const std::string& prompt, std::string& value) const;
	// 类型/状态解析
	std::string getDeviceTypeText(DeviceType type) const;
	std::string getDeviceStatusText(DeviceStatus status) const;
	void printDevice(const Device& device) const;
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

	// 解析文件数据
	bool parseInt(const std::string& text, int& value) const;
	bool parseDouble(const std::string& text, double& value) const;
	bool parseDeviceLine(const std::string& line, Device& device) const;
	bool parseRecordLine(const std::string& line, SensorRecord& record) const;
	bool isValidHumidity(const double value) const;
	bool isValidThanZero(const double value) const;
	bool isValidId(const int value) const;
	bool isValidTimestamp(const std::string& timestamp) const;
	// 文件管理
	bool ensureFileExists(const std::string& filePath) const;
	bool loadDevices();
	bool saveDevices(const std::map<int, Device>& devices) const;
	bool loadRecords();
	bool appendRecord(const SensorRecord& record) const;
};

