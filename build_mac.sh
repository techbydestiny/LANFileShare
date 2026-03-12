#!/bin/bash
g++ -std=c++17 -o LANFileShare \
    src/main.cpp \
    src/DeviceDiscovery.cpp \
    src/FileTransfer.cpp \
    src/tinyfiledialogs.c \
    -Iinclude \
    -framework Cocoa \
    -framework AppKit
echo "Build complete! Run with: ./LANFileShare"