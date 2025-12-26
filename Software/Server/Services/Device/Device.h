#ifndef _Device_h
#define _Device_h
#include "./DeviceAuthService.h"
#include "./DeviceDataService.h"


class Device {
private:
    DeviceAuthService authService;
    DeviceDataService dataService;
public:
    Device();
    ~Device();
    // 设备相关功能
};


#endif