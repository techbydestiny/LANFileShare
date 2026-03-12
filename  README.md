# LAN File Share - Cross-Platform AirDrop Style

A C++ application for sharing files over LAN with automatic device discovery, works on **Windows and Mac**!

## Features

- 🔍 **Automatic Device Discovery** - Find nearby devices on the same network
- 📁 **Native File Picker** - Select any file from your computer
- 📤 **Fast File Transfer** - TCP-based reliable file transfer
- 📥 **Auto Receive** - Automatically save received files to `Received/` folder
- 💻 **Terminal Interface** - Simple and intuitive CLI
- 🌐 **Cross-Platform** - Works on Windows and Mac!

## Requirements

### For Mac:
- macOS 10.15+
- C++17 compiler (clang++)
- Xcode Command Line Tools

### For Windows:
- Windows 10/11
- MinGW-w64 (with g++) or Visual Studio
- CMake (optional)

## Building

### On Mac:
```bash
# Clone the repository
git clone https://github.com/yourusername/LANFileShare.git
cd LANFileShare

# Make the build script executable
chmod +x build_mac.sh

# Build
./build_mac.sh

# Run
./LANFileShare