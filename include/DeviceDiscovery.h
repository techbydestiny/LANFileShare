#pragma once
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <map>
#include "Platform.h"

struct DeviceInfo {
    std::string name;
    std::string ip;
    long long lastSeen;
};

class DeviceDiscovery {
public:
    DeviceDiscovery(const std::string& deviceName);
    ~DeviceDiscovery();
    
    void startDiscovery();
    void stopDiscovery();
    std::vector<DeviceInfo> getDevices();
    void refresh();

private:
    std::string deviceName;
    std::atomic<bool> running;
    std::thread broadcastThread;
    std::thread listenThread;
    std::mutex devicesMutex;
    std::map<std::string, DeviceInfo> devices;
    
    static const int BROADCAST_PORT = 5000;
    static const int DISCOVERY_INTERVAL = 3;
    static const int DEVICE_TIMEOUT = 10;
    
    void broadcastPresence();
    void listenForDevices();
    void cleanupOldDevices();
};