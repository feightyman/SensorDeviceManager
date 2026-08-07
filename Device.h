#pragma once
#include <string>
// 设备类型
enum class DeviceType
{
    TemperatureSensor = 1,
    HumiditySensor,
    LightSensor,
    AirQualitySensor,
    Other
};

// 设备状态
enum class DeviceStatus
{
    Active = 1,
    Offline,        // 离线，不能添加测量记录
    Maintenance     // 维护中，不能添加测量记录
};

// 设备
struct Device
{
    int id{};                 // 设备编号，必须大于 0，并且不能重复
    std::string name;
    DeviceType type;
    std::string location;   // 设备安装位置
    DeviceStatus status;
    std::string unit;       // 数据单位，例如 C、%RH、lux
};