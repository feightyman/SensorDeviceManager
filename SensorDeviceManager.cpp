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
#include <cstdlib>
#include <utility>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#define DEVICE_FILE_PATH "data/devices.csv"
#define RECORD_FILE_PATH "data/records.csv"

namespace
{
	void removeTemporaryFile(const std::filesystem::path& temporaryPath)
	{
		namespace fs = std::filesystem;

		std::error_code error;
		const fs::file_status status = fs::symlink_status(temporaryPath, error);
		if (error == std::errc::no_such_file_or_directory)
		{
			return;
		}
		if (error)
		{
			std::cout
				<< "检查临时文件失败："
				<< temporaryPath
				<< "，原因："
				<< error.message()
				<< std::endl;
			return;
		}
		if (!fs::exists(status))
		{
			return;
		}
		if (!fs::is_regular_file(status))
		{
			std::cout
				<< "临时路径不是普通文件，未自动清理："
				<< temporaryPath
				<< std::endl;
			return;
		}

		fs::remove(temporaryPath, error);
		if (error)
		{
			std::cout
				<< "清理临时文件失败："
				<< temporaryPath
				<< "，原因："
				<< error.message()
				<< std::endl;
		}
	}

	bool commitTemporaryFile(
		const std::filesystem::path& temporaryPath,
		const std::filesystem::path& targetPath)
	{
		namespace fs = std::filesystem;

		std::error_code error;
		if (!fs::exists(targetPath, error) || error)
		{
			std::cout
				<< "正式文件不存在或无法访问："
				<< targetPath
				<< std::endl;
			removeTemporaryFile(temporaryPath);
			return false;
		}

		fs::path backupPath = targetPath;
		backupPath += ".bak";

		fs::copy_file(
			targetPath,
			backupPath,
			fs::copy_options::overwrite_existing,
			error
		);
		if (error)
		{
			std::cout
				<< "创建备份文件失败："
				<< backupPath
				<< "，原因："
				<< error.message()
				<< std::endl;
			removeTemporaryFile(temporaryPath);
			removeTemporaryFile(backupPath);
			return false;
		}

		if (!MoveFileExW(
			temporaryPath.c_str(),
			targetPath.c_str(),
			MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH
		))
		{
			const std::error_code moveError(
				static_cast<int>(GetLastError()),
				std::system_category()
			);

			bool originalIsAvailable = false;
			std::error_code existsError;
			const bool targetExists = fs::exists(targetPath, existsError);
			if (!existsError && targetExists)
			{
				originalIsAvailable = true;
			}
			else if (!existsError)
			{
				std::error_code restoreError;
				fs::copy_file(
					backupPath,
					targetPath,
					fs::copy_options::overwrite_existing,
					restoreError
				);
				if (restoreError)
				{
					std::cout
						<< "恢复原文件失败，备份保留在："
						<< backupPath
						<< "，原因："
						<< restoreError.message()
						<< std::endl;
				}
				else
				{
					originalIsAvailable = true;
				}
			}

			if (originalIsAvailable)
			{
				removeTemporaryFile(temporaryPath);
				removeTemporaryFile(backupPath);
			}

			std::cout
				<< "替换正式文件失败："
				<< targetPath
				<< "，原因："
				<< moveError.message()
				<< (originalIsAvailable
					? "。原文件保持不变。"
					: "。临时文件和备份文件已保留。")
				<< std::endl;
			return false;
		}

		error.clear();
		fs::remove(backupPath, error);
		if (error)
		{
			std::cout
				<< "数据保存成功，但删除备份文件失败："
				<< backupPath
				<< "，原因："
				<< error.message()
				<< std::endl;
		}

		return true;
	}

}

SensorDeviceManager::SensorDeviceManager()
{
	if (!loadDevices())
	{
		m_initialized = false;
		return;
	}
	if (!loadRecords())
	{
		m_initialized = false;
		return;
	}
	m_initialized = true;
}

bool SensorDeviceManager::isValidHumidity(const double value) const
{
	return value >= 0 && value <= 100;
}


bool SensorDeviceManager::isValidThanZero(const double value) const
{
	return value >= 0;
}

bool SensorDeviceManager::isValidId(const int value) const
{
	return value > 0 && value <= 99999;
}

void SensorDeviceManager::run()
{
	if (!m_initialized)
	{
		std::cout << "程序初始化失败，已退出" << std::endl;
		return;
	}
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

bool SensorDeviceManager::inputString(const std::string& prompt, std::string& value) const
{
	std::cout << prompt;
	if (!std::getline(std::cin, value))
	{
		return false;
	}
	return true;
}

void SensorDeviceManager::addDevice()
{
	auto candidateDevices = m_devices;
	Device device{};
	while (true)
	{
		std::cout << "请输入要添加设备的设备号：" << std::endl;
		int inputId{};

		if (!readMenuChoice(1, 99999, inputId))
		{
			return;
		}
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
				if (!inputString("请输入该设备名称：\n", device.name))
				{
					return;
				}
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
				if (!inputString("请输入该设备的安装位置：\n", device.location))
				{
					return;
				}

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
				if (!inputString("请输入测量单位：\n", device.unit))
				{
					return;
				}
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
	for (const auto& [key, value] : m_devices)
	{
		printDevice(value);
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
	printDevice(device);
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
		if (!inputString("请修改该设备名称：\n", modifyDevice.name))
		{
			return;
		}
		if (modifyDevice.name.find(',') != std::string::npos)
		{
			std::cout << "输入中不能含有','，请重新输入" << std::endl;
			continue;
		}
		break;
	}


	while (true)
	{
		if (!inputString("请输入该设备的安装位置：\n", modifyDevice.location))
		{
			return;
		}
		if (modifyDevice.location.find(',') != std::string::npos)
		{
			std::cout << "输入中不能含有','，请重新输入" << std::endl;
			continue;
		}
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
	Device& device = it->second;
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
		!isValidHumidity(sensorRecord.value))
	{
		std::cout << "湿度必须在 0 到 100 之间" << std::endl;
		return;
	}

	if ((device.type == DeviceType::LightSensor ||
		device.type == DeviceType::AirQualitySensor) &&
		!isValidThanZero(sensorRecord.value))
	{
		std::cout << "测量值不能小于 0" << std::endl;
		return;
	}
	sensorRecord.timestamp = getCurrentTimestamp();
	if (sensorRecord.timestamp.empty())
	{
		std::cout << "获取当前时间戳失败，该条记录插入失败" << std::endl;
		return;
	}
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

	for (const SensorRecord& sensorRecord : m_records)
	{
		auto deviceIt = m_devices.find(sensorRecord.deviceId);
		if (deviceIt == m_devices.end())
		{
			std::cout << "跳过无法关联设备的测量记录，设备ID："
				<< sensorRecord.deviceId << std::endl;
			continue;
		}
		std::cout
			<< "设备ID："
			<< sensorRecord.deviceId
			<< "\t测量数据："
			<< sensorRecord.value << deviceIt->second.unit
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

	for (auto it = m_records.rbegin(); it != m_records.rend(); ++it)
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
	char extraCharacter{};
	if (
		textStream >> parseValue &&
		!(textStream >> extraCharacter)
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
	char extraCharacter{};

	if (
		textStream >> parseValue &&
		!(textStream >> extraCharacter) &&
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
	if (std::count(line.begin(), line.end(), ',') != 5)
	{
		std::cout << "跳过字段数量错误的数据：" << line;
		return false;
	}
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
	if (!isValidId(idValue) ||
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
	if (std::count(line.begin(), line.end(), ',') != 2)
	{
		std::cout << "跳过字段数量错误的数据：" << line;
		return false;
	}
	std::string id{};
	std::string value{};
	std::string time{};
	std::stringstream linestream(line);
	if (!std::getline(linestream, id, ',') ||
		!std::getline(linestream, value, ',') ||
		!std::getline(linestream, time))
	{
		std::cout << "跳过读取失败的数据：" << line;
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
	if (!isValidId(parseId) ||
		!isValidTimestamp(time))
	{
		std::cout << "跳过字段不合法的数据：" << line;
		return false;
	}
	auto it = m_devices.find(parseId);
	if (it == m_devices.end())
	{
		std::cout << "跳过设备编号不存在的数据：" << line;
		return false;
	}
	if (it->second.type == DeviceType::HumiditySensor &&
		!isValidHumidity(parseValue))
	{
		std::cout << "跳过湿度字段不合法的数据：" << line;
		return false;
	}
	if ((it->second.type == DeviceType::LightSensor ||
		it->second.type == DeviceType::AirQualitySensor) &&
		!isValidThanZero(parseValue))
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
	auto tempDevices = m_devices;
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
		n++;
		Device device{};
		if (line.empty())
		{
			std::cout << "第" << n << "行内容为空" << std::endl;
			continue;
		}
		if (!parseDeviceLine(line, device))
		{
			std::cout << "\t第" << n << "行" << std::endl;
			continue;
		}
		auto result = tempDevices.emplace(std::make_pair(device.id, device));
		if (!result.second)
		{
			std::cout << "跳过重复的编号：" << device.id << std::endl;
			continue;
		}
	}
	if (ifs.bad() || (ifs.fail() && !ifs.eof()))
	{
		return false;
	}
	ifs.close();
	m_devices.swap(tempDevices);
	return true;
}

bool SensorDeviceManager::saveDevices(const std::map<int, Device>& devices) const
{
	namespace fs = std::filesystem;

	const fs::path targetPath(DEVICE_FILE_PATH);
	fs::path temporaryPath = targetPath;
	temporaryPath += ".tmp";

	std::ofstream ofs(
		temporaryPath,
		std::ios::trunc | std::ios::out
	);
	if (!ofs.is_open())
	{
		std::cout
			<< "临时文件打开失败："
			<< temporaryPath
			<< std::endl;
		removeTemporaryFile(temporaryPath);
		return false;
	}
	for (const auto& [id, device] : devices)
	{
		ofs << id << ','
			<< device.name << ','
			<< static_cast<int>(device.type) << ','
			<< device.location << ','
			<< static_cast<int>(device.status) << ','
			<< device.unit << '\n';
	}

	ofs.flush();
	if (!ofs)
	{
		std::cout << "写入设备临时文件失败" << std::endl;
		ofs.close();
		removeTemporaryFile(temporaryPath);
		return false;
	}

	ofs.close();
	if (ofs.fail())
	{
		std::cout << "关闭设备临时文件失败" << std::endl;
		removeTemporaryFile(temporaryPath);
		return false;
	}

	if (!commitTemporaryFile(temporaryPath, targetPath))
	{
		return false;
	}

	return true;
}

bool SensorDeviceManager::loadRecords()
{
	auto tempRecords = m_records;
	if (!ensureFileExists(RECORD_FILE_PATH))
	{
		return false;
	}
	std::ifstream ifs;
	ifs.open(RECORD_FILE_PATH, std::ios::in);
	if (!ifs.is_open())
	{
		std::cout << "文件打开失败" << std::endl;
		return false;
	}
	std::string line;
	int n{};
	while (std::getline(ifs, line))
	{
		n++;
		SensorRecord record;
		if (line.empty())
		{
			std::cout << "第" << n << "行内容为空" << std::endl;
			continue;
		}
		if (!parseRecordLine(line, record))
		{
			std::cout << "\t第" << n << "行" << std::endl;
			continue;
		}
		tempRecords.push_back(record);
	}
	if (ifs.bad() || (ifs.fail() && !ifs.eof()))
	{
		return false;
	}
	ifs.close();
	m_records.swap(tempRecords);
	return true;
}

bool SensorDeviceManager::appendRecord(const SensorRecord& record) const
{
	namespace fs = std::filesystem;

	const fs::path targetPath(RECORD_FILE_PATH);
	fs::path temporaryPath = targetPath;
	temporaryPath += ".tmp";

	std::error_code copyError;
	fs::copy_file(
		targetPath,
		temporaryPath,
		fs::copy_options::overwrite_existing,
		copyError
	);
	if (copyError)
	{
		std::cout
			<< "复制记录文件到临时文件失败："
			<< copyError.message()
			<< std::endl;
		removeTemporaryFile(temporaryPath);
		return false;
	}

	bool needsLineBreak = false;
	std::ifstream temporaryInput(
		temporaryPath,
		std::ios::in | std::ios::binary | std::ios::ate
	);
	if (!temporaryInput.is_open())
	{
		std::cout
			<< "检查记录临时文件失败："
			<< temporaryPath
			<< std::endl;
		removeTemporaryFile(temporaryPath);
		return false;
	}

	const std::streampos fileSize = temporaryInput.tellg();
	if (fileSize < 0)
	{
		std::cout << "读取记录临时文件大小失败" << std::endl;
		temporaryInput.close();
		removeTemporaryFile(temporaryPath);
		return false;
	}

	if (fileSize > 0)
	{
		temporaryInput.seekg(-1, std::ios::end);
		char lastCharacter{};
		if (!temporaryInput.get(lastCharacter))
		{
			std::cout << "读取记录临时文件末尾失败" << std::endl;
			temporaryInput.close();
			removeTemporaryFile(temporaryPath);
			return false;
		}
		needsLineBreak = lastCharacter != '\n';
	}
	temporaryInput.close();
	if (temporaryInput.fail())
	{
		std::cout << "关闭记录临时文件失败" << std::endl;
		removeTemporaryFile(temporaryPath);
		return false;
	}

	std::ofstream ofs(
		temporaryPath,
		std::ios::out | std::ios::app
	);
	if (!ofs.is_open())
	{
		std::cout
			<< "记录临时文件打开失败："
			<< temporaryPath
			<< std::endl;
		removeTemporaryFile(temporaryPath);
		return false;
	}

	if (needsLineBreak)
	{
		ofs << '\n';
	}
	ofs << record.deviceId << ','
		<< record.value << ','
		<< record.timestamp << '\n';

	ofs.flush();
	if (!ofs)
	{
		std::cout << "写入记录临时文件失败" << std::endl;
		ofs.close();
		removeTemporaryFile(temporaryPath);
		return false;
	}

	ofs.close();
	if (ofs.fail())
	{
		std::cout << "关闭记录临时文件失败" << std::endl;
		removeTemporaryFile(temporaryPath);
		return false;
	}

	if (!commitTemporaryFile(temporaryPath, targetPath))
	{
		return false;
	}

	return true;
}

// 类型/状态解析
std::string SensorDeviceManager::getDeviceTypeText(DeviceType type) const
{
	switch (type)
	{
	case DeviceType::TemperatureSensor:
		return "温度传感器";
	case DeviceType::HumiditySensor:
		return "湿度传感器";
	case DeviceType::LightSensor:
		return "光照传感器";
	case DeviceType::AirQualitySensor:
		return "空气质量传感器";
	default:
		return "其它";
	}
}
std::string SensorDeviceManager::getDeviceStatusText(DeviceStatus status) const
{
	switch (status)
	{
	case DeviceStatus::Active:
		return "正常工作";
	case DeviceStatus::Offline:
		return "离线";
	case DeviceStatus::Maintenance:
		return "维护中";
	default:
		return "未知状态";
	}
}

void SensorDeviceManager::printDevice(const Device& device) const
{
	std::string type{};
	std::string status{};
	type = getDeviceTypeText(device.type);
	status = getDeviceStatusText(device.status);
	std::cout
		<< "设备ID：" << device.id
		<< "\t设备名称：" << device.name
		<< "\t设备类型：" << type
		<< "\t设备安装位置：" << device.location
		<< "\t设备状态：" << status << std::endl;
}

bool SensorDeviceManager::isValidTimestamp(const std::string& timestamp) const
{
	if (timestamp.size() != 19 ||
		timestamp[4] != '-' || timestamp[7] != '-' ||
		timestamp[10] != ' ' ||
		timestamp[13] != ':' || timestamp[16] != ':')
	{
		return false;
	}

	for (std::size_t i = 0; i < timestamp.size(); ++i)
	{
		if (i == 4 || i == 7 || i == 10 ||
			i == 13 || i == 16)
		{
			continue;
		}

		if (timestamp[i] < '0' || timestamp[i] > '9')
		{
			return false;
		}
	}

	int year{}, month{}, day{};
	int hour{}, minute{}, second{};

	if (!parseInt(timestamp.substr(0, 4), year) ||
		!parseInt(timestamp.substr(5, 2), month) ||
		!parseInt(timestamp.substr(8, 2), day) ||
		!parseInt(timestamp.substr(11, 2), hour) ||
		!parseInt(timestamp.substr(14, 2), minute) ||
		!parseInt(timestamp.substr(17, 2), second))
	{
		return false;
	}

	if (year < 1 || month < 1 || month > 12 ||
		hour > 23 || minute > 59 || second > 59)
	{
		return false;
	}

	static constexpr int daysInMonth[] =
	{
		31, 28, 31, 30, 31, 30,
		31, 31, 30, 31, 30, 31
	};

	int maxDay = daysInMonth[month - 1];
	const bool leapYear =
		year % 400 == 0 ||
		(year % 4 == 0 && year % 100 != 0);

	if (month == 2 && leapYear)
	{
		++maxDay;
	}

	return day >= 1 && day <= maxDay;
}