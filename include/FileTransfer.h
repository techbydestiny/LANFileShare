#pragma once
#include <string>
#include <fstream>
#include <thread>
#include "Platform.h"

class FileTransfer {
public:
    FileTransfer();
    ~FileTransfer();
    
    bool sendFile(const std::string& filePath, const std::string& targetIP);

private:
    static const int TRANSFER_PORT = 6000;
    static const int CHUNK_SIZE = 8192;
    std::thread receiverThread;
    
    void receiverLoop();
    bool receiveFile(SocketHandle clientSocket);
};