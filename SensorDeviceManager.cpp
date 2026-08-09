#include "SensorDeviceManager.h"
#include <iostream>
#include <limits>
#include <string>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <system_error>

#define DEVICE_FILE_PATH "data/devices.csv"
#define RECORD_FILE_RATH "data/records.csv"

SensorDeviceManager::SensorDeviceManager()
{
	loadDevices();
	loadRecords();
}

bool SensorDeviceManager::isValidHumidity(const double value) const
{
	return value >= 0 && value <= 100;
}


bool SensorDeviceManager::isValidThanZero(const int value) const
{
	return value >= 0;
}

void SensorDeviceManager::run()
{
	while (true)
	{
		// 显示主菜单
		showMainMenu();
		int mainChoice{};
		if (!readMenuChoice(0, 2, mainChoice))
		{
			std::cout << "\n输入结束，程序已退出" << std::endl;
			return;
		}
		switch (mainChoice)
		{
		case 0:
			// 退出系统
			std::cout << "\n感谢使用，程序已退出" << std::endl;
			return;
		case 1:
			// 设备管理
			runDeviceMenu();
			break;
		case 2:
			// 传感器数据管理
			runRecordMenu();
			break;
		default:
			std::cout << "请输入正确的选项" << std::endl;
			break;
		}
		system("pause");
		system("cls");
	}
}

void SensorDeviceManager::showMainMenu() const
{
	std::cout << "========== 设备管理与传感器数据记录系统 ==========\n"
		<< std::endl;
	std::cout << "	1. 设备管理\n"
		<< "	2. 传感器数据管理\n"
		<< "	0. 退出系统" << std::endl;
}

void SensorDeviceManager::showDeviceMenu() const
{
	std::cout << "========== 设备管理 ==========\n"
		<< std::endl;
	std::cout << "	1. 添加设备\n"
		<< "	2. 显示全部设备\n"
		<< "	3. 查询设备\n"
		<< "	4. 修改设备\n"
		<< "	5. 删除设备\n"
		<< "	6. 修改设备状态\n"
		<< "	0. 返回主菜单" << std::endl;
}

void SensorDeviceManager::runDeviceMenu()
{
	while (true)
	{
		showDeviceMenu();
		int deviceChoice{};

		if (!readMenuChoice(0, 6, deviceChoice))
		{
			return;
		}

		switch (deviceChoice)
		{
		case 0:
			return;
		case 1:
			// 添加设备
			addDevice();
			break;
		case 2:
			// 显示所有设备
			showAllDevices();
			break;
		case 3:
			// 查找设备
			findDevice();
			break;
		case 4:
			// 修改设备
			modifyDevice();
			break;
		case 5:
			// 删除设备
			deleteDevice();
			break;
		case 6:
			// 修改设备状态
			changeDeviceStatus();
			break;
		}
		system("pause");
		system("cls");
	}
}

// 处理输入选项
bool SensorDeviceManager::readMenuChoice(int minChoice, int maxChoice, int& choice) const
{
	std::string line{};
	while (true)
	{
		if (!std::getline(std::cin, line))
		{
			return false;
		}
		std::stringstream input(line);
		int parsedChoice{};
		char extraCharacter{};
		if (input >> parsedChoice &&
			!(input >> extraCharacter) &&
			parsedChoice >= minChoice &&
			parsedChoice <= maxChoice)
		{
			choice = parsedChoice;
			return true;
		}
		std::cout
			<< "请输入"
			<< minChoice
			<< "到"
			<< maxChoice
			<< "之间的整数：";
	}
}

std::string SensorDeviceManager::inputString(const std::string& prompt) const
{
	std::cout << prompt;
	std::string line;
	std::getline(std::cin, line);
	return line;
}

void SensorDeviceManager::addDevice()
{
	auto candidateDevices = m_devices;
	Device device{};
	while (true)
	{
		std::cout << "请输入要添加设备的设备号：" << std::endl;
		int inputId{};

		readMenuChoice(1, 99999, inputId);
		auto it = candidateDevices.find(inputId);
		if (it != candidateDevices.end())
		{
			std::cout << "该设备号已存在，请重试" << std::endl;
			continue;
		}
		else
		{
			device.id = inputId;
			
			while (true)
			{
				device.name = inputString("请输入该设备名称：\n");
				if (device.name.find(',') != std::string::npos)
				{
					std::cout << "输入中不能含有','，请重新输入" << std::endl;
					continue;
				}
				break;
			}

			std::cout
				<< "请选择设备类型：\n"
				<< "1. 温度传感器\n"
				<< "2. 湿度传感器\n"
				<< "3. 光照传感器\n"
				<< "4. 空气质量传感器\n"
				<< "5. 其他\n";
			int typeChoice{};
			if (!readMenuChoice(1, 5, typeChoice))
			{
				return;
			}
			device.type = static_cast<DeviceType>(typeChoice);
			
			while (true)
			{
				device.location = inputString("请输入该设备的安装位置：\n");
				if (device.location.find(',') != std::string::npos)
				{
					std::cout << "输入中不能含有','，请重新输入" << std::endl;
					continue;
				}
				break;
			}

			std::cout
				<< "请输入设备的状态：\n"
				<< "1. 正常工作\n"
				<< "2. 离线\n"
				<< "3. 维护中\n";
			int statusChoice{};
			if (!readMenuChoice(1, 3, statusChoice))
			{
				return;
			}
			device.status = static_cast<DeviceStatus>(statusChoice);
			switch (device.type)
			{
			case DeviceType::TemperatureSensor:
				device.unit = "C";
				break;
			case DeviceType::HumiditySensor:
				device.unit = "%RH";
				break;
			case DeviceType::LightSensor:
				device.unit = "lux";
				break;
			case DeviceType::AirQualitySensor:
				device.unit = "AQI";
				break;
			default:
				device.unit = inputString("请输入测量单位：\n");
				break;
			}
			candidateDevices.insert(std::make_pair(device.id, device));

			if (!saveDevices(candidateDevices))
			{
				std::cout << "添加失败" << std::endl;
				return;
			}
			m_devices.swap(candidateDevices);
			std::cout << "添加成功" << std::endl;
			return;
		}
	}
}
void SensorDeviceManager::showAllDevices() const
{
	if (m_devices.empty())
	{
		std::cout << "当前不存在设备" << std::endl;
		return;
	}
	std::string type;
	std::string status;
	for (const auto& [key, value] : m_devices)
	{
		switch (value.type)
		{
		case DeviceType::TemperatureSensor:
			type = "温度传感器";
			break;
		case DeviceType::HumiditySensor:
			type = "湿度传感器";
			break;
		case DeviceType::LightSensor:
			type = "光照传感器";
			break;
		case DeviceType::AirQualitySensor:
			type = "空气质量传感器";
			break;
		default:
			type = "其它";
			break;
		}
		switch (value.status)
		{
		case DeviceStatus::Active:
			status = "正常工作";
			break;
		case DeviceStatus::Offline:
			status = "离线";
			break;
		case DeviceStatus::Maintenance:
			status = "维护中";
			break;
		}
		std::cout
			<< "设备ID：" << value.id
			<< "\t设备名称：" << value.name
			<< "\t设备类型：" << type
			<< "\t设备安装位置：" << value.location
			<< "\t设备状态：" << status << std::endl;
	}
}

void SensorDeviceManager::findDevice() const
{
	if (m_devices.empty())
	{
		std::cout << "当前不存在设备" << std::endl;
		return;
	}
	std::cout << "请输入要查找设备的编号：" << std::endl;
	int inputId{};
	if (!readMenuChoice(1, 99999, inputId))
	{
		return;
	}
	auto it = m_devices.find(inputId);
	if (it == m_devices.end())
	{
		std::cout << "该设备不存在" << std::endl;
		return;
	}
	const Device& device = it->second;
	std::string type;
	std::string status;
	switch (device.type)
	{
	case DeviceType::TemperatureSensor:
		type = "温度传感器";
		break;
	case DeviceType::HumiditySensor:
		type = "湿度传感器";
		break;
	case DeviceType::LightSensor:
		type = "光照传感器";
		break;
	case DeviceType::AirQualitySensor:
		type = "空气质量传感器";
		break;
	default:
		type = "其它";
		break;
	}
	switch (device.status)
	{
	case DeviceStatus::Active:
		status = "正常工作";
		break;
	case DeviceStatus::Offline:
		status = "离线";
		break;
	case DeviceStatus::Maintenance:
		status = "维护中";
		break;
	}
	std::cout << "查询成功：\n"
		<< "设备ID：" << inputId
		<< "\t设备名称：" << device.name
		<< "\t设备类型：" << type
		<< "\t设备安装位置：" << device.location
		<< "\t设备状态：" << status << std::endl;
}

void SensorDeviceManager::modifyDevice()
{
	auto candidateDevices = m_devices;
	if (candidateDevices.empty())
	{
		std::cout << "当前不存在设备" << std::endl;
		return;
	}
	std::cout << "请输入要修改设备的编号：" << std::endl;
	int inputId{};
	if (!readMenuChoice(1, 99999, inputId))
	{
		return;
	}
	auto it = candidateDevices.find(inputId);
	if (it == candidateDevices.end())
	{
		std::cout << "该设备不存在" << std::endl;
		return;
	}
	Device modifyDevice = it->second;
	
	while (true)
	{
		modifyDevice.name = inputString("请修改该设备名称：\n");
		if (modifyDevice.name.find(',') != std::string::npos)
		{
			std::cout << "输入中不能含有','，请重新输入" << std::endl;
			continue;
		}
		break;
	}

	std::cout
		<< "请选择设备类型：\n"
		<< "1. 温度传感器\n"
		<< "2. 湿度传感器\n"
		<< "3. 光照传感器\n"
		<< "4. 空气质量传感器\n"
		<< "5. 其他\n";
	int typeChoice{};
	if (!readMenuChoice(1, 5, typeChoice))
	{
		return;
	}
	modifyDevice.type = static_cast<DeviceType>(typeChoice);
	while (true)
	{
		modifyDevice.location = inputString("请输入该设备的安装位置：\n");
		if (modifyDevice.location.find(',') != std::string::npos)
		{
			std::cout << "输入中不能含有','，请重新输入" << std::endl;
			continue;
		}
		break;
	}


	switch (modifyDevice.type)
	{
	case DeviceType::TemperatureSensor:
		modifyDevice.unit = "C";
		break;
	case DeviceType::HumiditySensor:
		modifyDevice.unit = "%RH";
		break;
	case DeviceType::LightSensor:
		modifyDevice.unit = "lux";
		break;
	case DeviceType::AirQualitySensor:
		modifyDevice.unit = "AQI";
		break;
	default:
		modifyDevice.unit = inputString("请输入测量单位：\n");
		break;
	}
	it->second = modifyDevice;

	if (!saveDevices(candidateDevices))
	{
		std::cout << "修改失败" << std::endl;
		return;
	}
	m_devices.swap(candidateDevices);
	std::cout << "修改成功" << std::endl;
}

void SensorDeviceManager::deleteDevice()
{
	auto candidateDevices = m_devices;
	if (candidateDevices.empty())
	{
		std::cout << "当前不存在设备" << std::endl;
		return;
	}
	std::cout << "请输入要删除设备的编号：" << std::endl;
	int inputId{};
	if (!readMenuChoice(1, 99999, inputId))
	{
		return;
	}
	auto it = candidateDevices.find(inputId);
	if (it == candidateDevices.end())
	{
		std::cout << "该设备不存在" << std::endl;
		return;
	}
	if (std::find_if(
		m_records.begin(),
		m_records.end(),
		[inputId](const SensorRecord& sensorRecord)
		{
			return sensorRecord.deviceId == inputId;
		}
	) != m_records.end()
		)
	{
		std::cout << "该设备存在测量记录，无法删除" << std::endl;
		return;
	}
	candidateDevices.erase(it);
	if (!saveDevices(candidateDevices))
	{
		std::cout << "删除失败" << std::endl;
		return;
	}
	m_devices.swap(candidateDevices);
	std::cout << "删除成功" << std::endl;
}
void SensorDeviceManager::changeDeviceStatus()
{
	auto candidateDevices = m_devices;
	if (candidateDevices.empty())
	{
		std::cout << "当前不存在设备" << std::endl;
		return;
	}
	std::cout << "请输入要修改设备的编号：" << std::endl;
	int inputId{};
	if (!readMenuChoice(1, 99999, inputId))
	{
		return;
	}
	auto it = candidateDevices.find(inputId);
	if (it == candidateDevices.end())
	{
		std::cout << "该设备不存在" << std::endl;
		return;
	}
	Device& Device = it->second;
	std::cout
		<< "请输入设备的状态：\n"
		<< "1. 正常工作\n"
		<< "2. 离线\n"
		<< "3. 维护中\n";
	int statusChoice{};
	if (!readMenuChoice(1, 3, statusChoice))
	{
		return;
	}
	Device.status = static_cast<DeviceStatus>(statusChoice);

	if (!saveDevices(candidateDevices))
	{
		std::cout << "修改失败" << std::endl;
		return;
	}
	m_devices.swap(candidateDevices);
	std::cout << "修改成功" << std::endl;
}


/*-----------------------传感器记录管理-----------------------------*/

bool SensorDeviceManager::readDouble(double& value) const
{
	std::string line;
	while (true)
	{
		if (!std::getline(std::cin, line))
		{
			return false;
		}
		std::stringstream input(line);

		double parsedValue{};
		char extraCharacter{};
		if (input >> parsedValue &&
			!(input >> extraCharacter) &&
			std::isfinite(parsedValue))
		{
			value = parsedValue;
			return true;
		}
		std::cout << "请输入有效的测量值，例如 25.6：";
	}
}

void SensorDeviceManager::showRecordMenu() const
{
	std::cout << "========== 传感器数据管理 ==========\n"
		<< std::endl;
	std::cout << "\t1. 添加测量记录\n"
		<< "\t2. 显示全部测量记录\n"
		<< "\t3. 按设备编号查询记录\n"
		<< "\t4. 显示设备最新记录\n"
		<< "\t0. 返回主菜单" << std::endl;
}

void SensorDeviceManager::runRecordMenu()
{
	while (true)
	{
		showRecordMenu();
		int recordChoice;
		if (!readMenuChoice(0, 4, recordChoice))
		{
			return;
		}
		switch (recordChoice)
		{
		case 0:
			return;
		case 1:
			// 添加测量记录
			addSensorRecord();
			break;
		case 2:
			// 显示所有测量记录
			showAllRecords();
			break;
		case 3:
			// 按设备编号查询记录
			findRecordsByDevice();
			break;
		case 4:
			// 显示设备最新记录
			showLatestRecord();
			break;
		}
		system("pause");
		system("cls");
	}
}

std::string SensorDeviceManager::getCurrentTimestamp() const
{
	const auto now = std::chrono::system_clock::now();
	const std::time_t currentTime = std::chrono::system_clock::to_time_t(now);

	std::tm localTime{};

	if (localtime_s(&localTime, &currentTime) != 0)
	{
		return "";
	}

	std::ostringstream output;
	output << std::put_time(
		&localTime,
		"%Y-%m-%d %H:%M:%S"
	);
	return output.str();
}

void SensorDeviceManager::addSensorRecord()
{
	auto candidateRecords = m_records;
	if (m_devices.empty())
	{
		std::cout << "当前不存在设备" << std::endl;
		return;
	}
	std::cout << "请输入要添加记录对应的设备编号：" << std::endl;
	int inputId{};
	if (!readMenuChoice(1, 99999, inputId))
	{
		return;
	}
	auto it = m_devices.find(inputId);
	if (it == m_devices.end())
	{
		std::cout << "该设备不存在，无法添加记录" << std::endl;
		return;
	}
	const Device& device = it->second;
	if (device.status != DeviceStatus::Active)
	{
		std::cout << "该设备未处于正常工作状态，无法添加记录" << std::endl;
		return;
	}
	SensorRecord sensorRecord;
	sensorRecord.deviceId = inputId;
	std::cout
		<< "请输入测量值，单位为 "
		<< device.unit
		<< "：";
	if (!readDouble(sensorRecord.value))
	{
		return;
	}
	if (device.type == DeviceType::HumiditySensor &&
		isValidHumidity(sensorRecord.value))
	{
		std::cout << "湿度必须在 0 到 100 之间" << std::endl;
		return;
	}

	if ((device.type == DeviceType::LightSensor ||
		device.type == DeviceType::AirQualitySensor) &&
		isValidThanZero(sensorRecord.value))
	{
		std::cout << "测量值不能小于 0" << std::endl;
		return;
	}
	sensorRecord.timestamp = getCurrentTimestamp();
	candidateRecords.push_back(sensorRecord);
	if (!appendRecord(sensorRecord))
	{
		std::cout << "测量记录插入失败" << std::endl;
		return;
	}
	m_records.swap(candidateRecords);
	std::cout << "测量记录插入成功" << std::endl;
}

void SensorDeviceManager::showAllRecords() const
{
	if (m_records.empty())
	{
		std::cout << "当前不存在测量记录" << std::endl;
		return;
	}

	for (SensorRecord sensorRecord : m_records)
	{
		std::cout
			<< "设备ID："
			<< sensorRecord.deviceId
			<< "\t测量数据："
			<< sensorRecord.value << m_devices.at(sensorRecord.deviceId).unit
			<< "\t时间："
			<< sensorRecord.timestamp << std::endl;
	}
}

void SensorDeviceManager::findRecordsByDevice() const
{
	if (m_records.empty())
	{
		std::cout << "当前不存在测量记录" << std::endl;
		return;
	}
	std::cout << "请输入设备编号：" << std::endl;
	int inputId{};
	if (!readMenuChoice(1, 99999, inputId))
	{
		return;
	}

	auto deviceIt = m_devices.find(inputId);
	if (deviceIt == m_devices.end())
	{
		std::cout << "该设备不存在" << std::endl;
		return;
	}

	const Device& device = deviceIt->second;
	bool found{};

	for (const SensorRecord& record : m_records)
	{
		if (record.deviceId != inputId)
		{
			continue;
		}
		found = true;
		std::cout
			<< "设备ID：" << record.deviceId
			<< "\t测量数据：" << record.value << device.unit
			<< "\t时间：" << record.timestamp
			<< std::endl;
	}
	if (!found)
	{
		std::cout << "没有找到记录" << std::endl;
	}
}

void SensorDeviceManager::showLatestRecord() const
{
	if (m_records.empty())
	{
		std::cout << "当前不存在测量记录" << std::endl;
		return;
	}
	std::cout << "请输入设备编号：" << std::endl;
	int inputId{};
	if (!readMenuChoice(1, 99999, inputId))
	{
		return;
	}

	auto deviceIt = m_devices.find(inputId);

	if (deviceIt == m_devices.end())
	{
		std::cout << "该设备不存在" << std::endl;
		return;
	}

	for (auto it = m_records.rbegin(); it != m_records.rend(); --it)
	{
		if (it->deviceId == inputId)
		{
			std::cout
				<< "设备ID：" << it->deviceId
				<< "\t测量数据：" << it->value << deviceIt->second.unit
				<< "\t时间：" << it->timestamp
				<< std::endl;
			return;
		}
	}
	std::cout << "没有找到记录" << std::endl;
}

/*------------------------------文件管理-----------------------------*/


bool SensorDeviceManager::parseInt(const std::string& text, int& value) const
{
	std::stringstream textStream(text);
	int parseValue{};
	char extraCharactor{};
	if (
		textStream >> parseValue &&
		!(textStream >> extraCharactor)
		)
	{
		value = parseValue;
		return true;
	}
	return false;
}
bool SensorDeviceManager::parseDouble(const std::string& text, double& value) const
{
	std::stringstream textStream(text);
	double parseValue{};
	char extraCharactor{};

	if (
		textStream >> parseValue &&
		!(textStream >> extraCharactor) &&
		std::isfinite(parseValue)
		)
	{
		value = parseValue;
		return true;
	}
	return false;
}

bool SensorDeviceManager::parseDeviceLine(const std::string& line, Device& device) const
{
	std::string id{};
	std::string name{};
	std::string type{};
	std::string location{};
	std::string status{};
	std::string unit{};
	std::stringstream linestream(line);
	if (!std::getline(linestream, id, ',') ||
		!std::getline(linestream, name, ',') ||
		!std::getline(linestream, type, ',') ||
		!std::getline(linestream, location, ',') ||
		!std::getline(linestream, status, ',') ||
		!std::getline(linestream, unit))
	{
		std::cout << "跳过读取失败的数据：" << line;
		return false;
	}
	std::string extra;
	if (std::getline(linestream, extra))
	{
		std::cout << "跳过字段过多的数据：" << line;
		return false;
	}
	int idValue{};
	int typeValue{};
	int statusValue{};
	if (!parseInt(id, idValue) ||
		!parseInt(type, typeValue) ||
		!parseInt(status, statusValue))
	{
		std::cout << "跳过格式错误的数据：" << line;
		return false;
	}
	if (idValue <= 0 ||
		typeValue < 1 ||
		typeValue > 5 ||
		statusValue < 1 ||
		statusValue > 3 ||
		name.empty() ||
		location.empty() ||
		unit.empty())
	{
		std::cout << "跳过字段不合法的数据：" << line;
		return false;
	}
	Device parseDevice{};
	parseDevice.id = idValue;
	parseDevice.name = name;
	parseDevice.type = static_cast<DeviceType>(typeValue);
	parseDevice.location = location;
	parseDevice.status = static_cast<DeviceStatus>(statusValue);
	parseDevice.unit = unit;

	device = parseDevice;
	return true;
}
bool SensorDeviceManager::parseRecordLine(const std::string& line, SensorRecord& record) const
{
	std::string id{};
	std::string value{};
	std::string time{};
	std::stringstream linestream(line);
	if (!std::getline(linestream, id, ',') ||
		!std::getline(linestream, value, ',') ||
		!std::getline(linestream, time, ','))
	{
		std::cout << "跳过读取失败的数据：" << line;
		return false;
	}
	std::string extra;
	if (std::getline(linestream, extra))
	{
		std::cout << "跳过字段过多的数据：" << line;
		return false;
	}
	int parseId{};
	double parseValue{};


	if (!parseInt(id, parseId) ||
		!parseDouble(value, parseValue))
	{
		std::cout << "跳过格式错误的数据：" << line;
		return false;
	}
	if (parseId <= 0 ||
		time.empty())
	{
		std::cout << "跳过字段不合法的数据：" << line;
		return false;
	}
	if (m_devices.at(parseId).type == DeviceType::HumiditySensor &&
		isValidHumidity(parseValue))
	{
		std::cout << "跳过湿度字段不合法的数据：" << line;
		return false;
	}
	if ((m_devices.at(parseId).type == DeviceType::LightSensor ||
		m_devices.at(parseId).type == DeviceType::AirQualitySensor) &&
		isValidThanZero(parseValue))
	{
		std::cout << "跳过空气质量/光照强度字段不合法的数据：" << line;
		return false;
	}
	SensorRecord parseRecord{};
	parseRecord.deviceId = parseId;
	parseRecord.value = parseValue;

	parseRecord.timestamp = time;

	record = parseRecord;

	return true;
}

bool SensorDeviceManager::ensureFileExists(
	const std::string& filePath) const
{
	namespace fs = std::filesystem;

	const fs::path path(filePath);
	const fs::path parentPath = path.parent_path();

	std::error_code error;

	if (!parentPath.empty())
	{
		fs::create_directories(parentPath, error);

		if (error)
		{
			std::cout
				<< "创建文件夹失败："
				<< parentPath
				<< "，原因："
				<< error.message()
				<< std::endl;

			return false;
		}
	}

	// app 不会清空已有文件；文件不存在时会创建
	std::ofstream outputFile(
		path,
		std::ios::out | std::ios::app
	);

	if (!outputFile.is_open())
	{
		std::cout
			<< "创建文件失败："
			<< path
			<< std::endl;

		return false;
	}

	return true;
}

bool SensorDeviceManager::loadDevices()
{
	if (!ensureFileExists(DEVICE_FILE_PATH))
	{
		return false;
	}
	std::ifstream ifs;
	ifs.open(DEVICE_FILE_PATH, std::ios::in);
	if (!ifs.is_open())
	{
		std::cout << "文件打开失败" << std::endl;
		return false;
	}
	std::string line;
	int n{};
	while (std::getline(ifs, line))
	{
		Device device{};
		if (line.empty())
		{
			std::cout << "第" << n + 1 << "行内容为空" << std::endl;
			continue;
		}
		if (!parseDeviceLine(line, device))
		{
			std::cout << "\t第" << n + 1 << "行" << std::endl;
			continue;
		}
		auto result = m_devices.emplace(std::make_pair(device.id, device));
		if (!result.second)
		{
			std::cout << "跳过重复的编号：" << device.id << std::endl;
			continue;
		}
	}
	ifs.close();
	return true;
}

bool SensorDeviceManager::saveDevices(std::map<int, Device>& devices) const
{

	std::ofstream ofs;
	ofs.open(DEVICE_FILE_PATH, std::ios::trunc | std::ios::out);
	if (!ofs.is_open())
	{
		std::cout << "文件打开失败" << std::endl;
		return false;
	}
	for (const auto& [id, device] : devices)
	{
		ofs << id << ','
			<< device.name << ','
			<< static_cast<int>(device.type) << ','
			<< device.location << ','
			<< static_cast<int>(device.status) << ','
			<< device.unit << std::endl;
	}
	return true;
}

bool SensorDeviceManager::loadRecords()
{
	if (!ensureFileExists(RECORD_FILE_RATH))
	{
		return false;
	}
	std::ifstream ifs;
	ifs.open(RECORD_FILE_RATH, std::ios::in);
	if (!ifs.is_open())
	{
		std::cout << "文件打开失败" << std::endl;
		return false;
	}
	std::string line;
	int n{};
	while (std::getline(ifs, line))
	{
		SensorRecord record;
		if (line.empty())
		{
			std::cout << "第" << n + 1 << "行内容为空" << std::endl;
			continue;
		}
		if (!parseRecordLine(line, record))
		{
			std::cout << "\t第" << n + 1 << "行" << std::endl;
			continue;
		}
		m_records.push_back(record);
	}
	ifs.close();
	return true;
}

bool SensorDeviceManager::appendRecord(const SensorRecord& record) const
{
	std::ofstream ofs;
	ofs.open(RECORD_FILE_RATH, std::ios::out | std::ios::app);
	if (!ofs.is_open())
	{
		std::cout << "文件打开失败" << std::endl;
		return false;
	}

	ofs << record.deviceId << ','
		<< record.value << ','
		<< record.timestamp << std::endl;
	return true;
}
