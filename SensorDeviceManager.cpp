#include "SensorDeviceManager.h"
#include <iostream>
#include <limits>
void SensorDeviceManager::run()
{
	while (true)
	{
		// 显示主菜单
		showMainMenu();
		int choice = -1;
		while (true)
		{
			if (!(std::cin >> choice))
			{
				std::cin.clear();
				std::cin.ignore(
					std::numeric_limits<std::streamsize>::max(),
					'\n'
				);
				std::cout << "请输入正确的选项" << std::endl;
				continue;
			}
			break;
		}
		switch (choice)
		{
		case 0:
			// 退出系统
			std::cout << "感谢下次使用" << std::endl;
			return;
		case 1:
			// 设备管理
			break;
		case 2:
			// 传感器数据管理
			break;
		default:
			std::cout << "请输入正确的选项" << std::endl;
			break;
		}
	}
}

void SensorDeviceManager::showMainMenu()
{
	std::cout << "========== 设备管理与传感器数据记录系统 ==========" << std::endl;
	std::cout << std::endl;
	std::cout << "	1. 设备管理\n"
		<< "	2. 传感器数据管理\n"
		<< "	0. 退出系统" << std::endl;
}