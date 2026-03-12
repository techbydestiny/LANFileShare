#include <iostream>
#include <thread>
#include <chrono>
#include <vector>
#include <string>
#include <atomic>
#include "../include/DeviceDiscovery.h"
#include "../include/FileTransfer.h"
#include "../include/FilePicker.h"
#include "../include/Platform.h"

std::atomic<bool> running(true);

void printHeader() {
    std::cout << "\n╔════════════════════════════════╗\n";
    std::cout << "║     LAN File Share - AirDrop  ║\n";
    std::cout << "╚════════════════════════════════╝\n\n";
}

void printMenu() {
    std::cout << "Options:\n";
    std::cout << "  [1] Send file to nearby device\n";
    std::cout << "  [2] Refresh device list\n";
    std::cout << "  [3] Exit\n";
    std::cout << "\nChoose option: ";
}

int main() {
    // Initialize sockets for Windows
    if (!initSockets()) {
        std::cerr << "Failed to initialize network\n";
        return 1;
    }
    
    DeviceDiscovery discovery("Device-" + getHostname());
    FileTransfer transfer;
    
    std::thread discoveryThread([&discovery]() {
        discovery.startDiscovery();
    });
    
    printHeader();
    std::cout << "Waiting for nearby devices...\n";
    
    while (running) {
        auto devices = discovery.getDevices();
        
        if (!devices.empty()) {
            std::cout << "\n📱 Nearby Devices (" << devices.size() << " found):\n";
            for (size_t i = 0; i < devices.size(); ++i) {
                std::cout << "  [" << i + 1 << "] " << devices[i].name 
                         << " (" << devices[i].ip << ")\n";
            }
        }
        
        printMenu();
        
        int choice;
        std::cin >> choice;
        std::cin.ignore(); // Clear newline
        
        switch (choice) {
            case 1: {
                if (devices.empty()) {
                    std::cout << "No devices found. Please wait...\n";
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    continue;
                }
                
                int deviceChoice;
                std::cout << "Select device (1-" << devices.size() << "): ";
                std::cin >> deviceChoice;
                std::cin.ignore();
                
                if (deviceChoice < 1 || deviceChoice > devices.size()) {
                    std::cout << "Invalid choice!\n";
                    continue;
                }
                
                std::string filePath = FilePicker::openFileDialog();
                if (filePath.empty()) {
                    std::cout << "No file selected.\n";
                    continue;
                }
                
                std::cout << "\n📤 Sending: " << filePath << "\n";
                std::cout << "To: " << devices[deviceChoice - 1].name << "\n";
                
                if (transfer.sendFile(filePath, devices[deviceChoice - 1].ip)) {
                    std::cout << "✅ File sent successfully!\n";
                } else {
                    std::cout << "❌ Failed to send file.\n";
                }
                break;
            }
            
            case 2:
                discovery.refresh();
                std::cout << "Device list refreshed.\n";
                break;
                
            case 3:
                running = false;
                std::cout << "Shutting down...\n";
                break;
                
            default:
                std::cout << "Invalid option. Please try again.\n";
        }
    }
    
    discovery.stopDiscovery();
    discoveryThread.join();
    cleanupSockets();
    
    return 0;
}