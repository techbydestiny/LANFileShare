#include "../include/FileTransfer.h"
#include <iostream>
#include <fstream>
#include <cstring>
#include <filesystem>

const int FileTransfer::CHUNK_SIZE = 8192;

FileTransfer::FileTransfer() {
    receiverThread = std::thread(&FileTransfer::receiverLoop, this);
}

FileTransfer::~FileTransfer() {
    if (receiverThread.joinable()) {
        receiverThread.detach();
    }
}

bool FileTransfer::sendFile(const std::string& filePath, const std::string& targetIP) {
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filePath << "\n";
        return false;
    }
    
    long long fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::string filename = std::filesystem::path(filePath).filename().string();
    
    SocketHandle sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET_HANDLE) {
        std::cerr << "Failed to create socket\n";
        return false;
    }
    
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(TRANSFER_PORT);
    #ifdef _WIN32
        serverAddr.sin_addr.s_addr = inet_addr(targetIP.c_str());
    #else
        inet_pton(AF_INET, targetIP.c_str(), &serverAddr.sin_addr);
    #endif
    
    if (connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to connect to " << targetIP << "\n";
        CLOSE_SOCKET(sock);
        return false;
    }
    
    int nameLen = filename.length();
    send(sock, (char*)&nameLen, sizeof(nameLen), 0);
    send(sock, filename.c_str(), nameLen, 0);
    
    send(sock, (char*)&fileSize, sizeof(fileSize), 0);
    
    char buffer[CHUNK_SIZE];
    long long totalSent = 0;
    int progress = 0;
    
    while (totalSent < fileSize) {
        file.read(buffer, CHUNK_SIZE);
        int bytesRead = file.gcount();
        
        int sent = send(sock, buffer, bytesRead, 0);
        if (sent < 0) {
            std::cerr << "Error sending file\n";
            CLOSE_SOCKET(sock);
            return false;
        }
        
        totalSent += sent;
        
        int newProgress = static_cast<int>((totalSent * 100) / fileSize);
        if (newProgress > progress) {
            progress = newProgress;
            std::cout << "\rProgress: " << progress << "%" << std::flush;
        }
    }
    
    std::cout << "\n";
    file.close();
    CLOSE_SOCKET(sock);
    
    return true;
}

void FileTransfer::receiverLoop() {
    SocketHandle listenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSock == INVALID_SOCKET_HANDLE) {
        std::cerr << "Failed to create receiver socket\n";
        return;
    }
    
    int opt = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
    
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(TRANSFER_PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(listenSock, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to bind receiver socket\n";
        CLOSE_SOCKET(listenSock);
        return;
    }
    
    if (listen(listenSock, 5) < 0) {
        std::cerr << "Failed to listen on receiver socket\n";
        CLOSE_SOCKET(listenSock);
        return;
    }
    
    while (true) {
        sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        SocketHandle clientSock = accept(listenSock, (sockaddr*)&clientAddr, &clientLen);
        
        if (clientSock != INVALID_SOCKET_HANDLE) {
            std::thread([this, clientSock]() {
                receiveFile(clientSock);
            }).detach();
        }
    }
    
    CLOSE_SOCKET(listenSock);
}

bool FileTransfer::receiveFile(SocketHandle clientSocket) {
    std::filesystem::create_directories("Received");
    
    int nameLen;
    if (recv(clientSocket, (char*)&nameLen, sizeof(nameLen), 0) <= 0) {
        CLOSE_SOCKET(clientSocket);
        return false;
    }
    
    char filenameBuf[256];
    if (recv(clientSocket, filenameBuf, nameLen, 0) <= 0) {
        CLOSE_SOCKET(clientSocket);
        return false;
    }
    filenameBuf[nameLen] = '\0';
    std::string filename(filenameBuf);
    
    long long fileSize;
    if (recv(clientSocket, (char*)&fileSize, sizeof(fileSize), 0) <= 0) {
        CLOSE_SOCKET(clientSocket);
        return false;
    }
    
    std::string savePath = "Received/" + filename;
    std::ofstream file(savePath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to create file: " << savePath << "\n";
        CLOSE_SOCKET(clientSocket);
        return false;
    }
    
    std::cout << "\n📥 Receiving file: " << filename << " (" << fileSize << " bytes)\n";
    
    char buffer[CHUNK_SIZE];
    long long totalReceived = 0;
    int progress = 0;
    
    while (totalReceived < fileSize) {
        int bytesToRead = std::min(CHUNK_SIZE, static_cast<int>(fileSize - totalReceived));
        int bytesRead = recv(clientSocket, buffer, bytesToRead, 0);
        
        if (bytesRead <= 0) {
            std::cerr << "Error receiving file\n";
            break;
        }
        
        file.write(buffer, bytesRead);
        totalReceived += bytesRead;
        
        int newProgress = static_cast<int>((totalReceived * 100) / fileSize);
        if (newProgress > progress) {
            progress = newProgress;
            std::cout << "\rProgress: " << progress << "%" << std::flush;
        }
    }
    
    std::cout << "\n✅ File received: " << savePath << "\n\n";
    
    file.close();
    CLOSE_SOCKET(clientSocket);
    
    return true;
}