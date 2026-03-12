#include "../include/DeviceDiscovery.h"
#include <iostream>
#include <cstring>
#include <chrono>

DeviceDiscovery::DeviceDiscovery(const std::string& deviceName) 
    : deviceName(deviceName), running(false) {}

DeviceDiscovery::~DeviceDiscovery() {
    stopDiscovery();
}

void DeviceDiscovery::startDiscovery() {
    running = true;
    broadcastThread = std::thread(&DeviceDiscovery::broadcastPresence, this);
    listenThread = std::thread(&DeviceDiscovery::listenForDevices, this);
}

void DeviceDiscovery::stopDiscovery() {
    running = false;
    if (broadcastThread.joinable()) broadcastThread.join();
    if (listenThread.joinable()) listenThread.join();
}

void DeviceDiscovery::broadcastPresence() {
    SocketHandle sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET_HANDLE) {
        std::cerr << "Failed to create broadcast socket\n";
        return;
    }
    
    #ifdef _WIN32
        char broadcastEnable = 1;
    #else
        int broadcastEnable = 1;
    #endif
    setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable));
    
    sockaddr_in broadcastAddr{};
    broadcastAddr.sin_family = AF_INET;
    broadcastAddr.sin_port = htons(BROADCAST_PORT);
    broadcastAddr.sin_addr.s_addr = INADDR_BROADCAST;
    
    std::string message = "HELLO I_AM_" + deviceName;
    
    while (running) {
        sendto(sock, message.c_str(), message.length(), 0,
               (sockaddr*)&broadcastAddr, sizeof(broadcastAddr));
        
        for (int i = 0; i < DISCOVERY_INTERVAL && running; ++i) {
            sleepMs(1000);
        }
    }
    
    CLOSE_SOCKET(sock);
}

void DeviceDiscovery::listenForDevices() {
    SocketHandle sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET_HANDLE) {
        std::cerr << "Failed to create listen socket\n";
        return;
    }
    
    sockaddr_in listenAddr{};
    listenAddr.sin_family = AF_INET;
    listenAddr.sin_port = htons(BROADCAST_PORT);
    listenAddr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(sock, (sockaddr*)&listenAddr, sizeof(listenAddr)) < 0) {
        std::cerr << "Failed to bind listen socket\n";
        CLOSE_SOCKET(sock);
        return;
    }
    
    char buffer[256];
    sockaddr_in senderAddr;
    socklen_t senderLen = sizeof(senderAddr);
    
    while (running) {
        int bytesRead = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
                                 (sockaddr*)&senderAddr, &senderLen);
        
        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            std::string message(buffer);
            
            if (message.find("HELLO I_AM_") == 0) {
                std::string deviceName = message.substr(11);
                
                #ifdef _WIN32
                    char* ipStr = inet_ntoa(senderAddr.sin_addr);
                #else
                    char ipStr[INET_ADDRSTRLEN];
                    inet_ntop(AF_INET, &(senderAddr.sin_addr), ipStr, INET_ADDRSTRLEN);
                #endif
                std::string ip(ipStr);
                
                if (deviceName != this->deviceName) {
                    std::lock_guard<std::mutex> lock(devicesMutex);
                    devices[ip] = {
                        deviceName,
                        ip,
                        std::chrono::system_clock::now().time_since_epoch().count()
                    };
                }
            }
        }
        
        cleanupOldDevices();
    }
    
    CLOSE_SOCKET(sock);
}

void DeviceDiscovery::cleanupOldDevices() {
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    auto timeout = DEVICE_TIMEOUT * 1000000000LL;
    
    std::lock_guard<std::mutex> lock(devicesMutex);
    for (auto it = devices.begin(); it != devices.end();) {
        if (now - it->second.lastSeen > timeout) {
            it = devices.erase(it);
        } else {
            ++it;
        }
    }
}

std::vector<DeviceInfo> DeviceDiscovery::getDevices() {
    std::lock_guard<std::mutex> lock(devicesMutex);
    std::vector<DeviceInfo> result;
    for (const auto& pair : devices) {
        result.push_back(pair.second);
    }
    return result;
}

void DeviceDiscovery::refresh() {
    cleanupOldDevices();
}