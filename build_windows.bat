@echo off
g++ -std=c++17 -o LANFileShare.exe ^
    src/main.cpp ^
    src/DeviceDiscovery.cpp ^
    src/FileTransfer.cpp ^
    src/tinyfiledialogs.c ^
    -Iinclude ^
    -lws2_32 -lcomdlg32 -lole32
echo Build complete! Run with: LANFileShare.exe