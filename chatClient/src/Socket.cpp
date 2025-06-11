#include "../include/Socket.h"
#include "../include/Message.h"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <string>
#include <stdexcept>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <vector>
#include <cerrno>  // 用于 errno
#include <cstring>  // 用于 strerror

// TCPSocket 实现
void TCPSocket::create() {
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        throw std::runtime_error("TCP socket creation failed");
    }
}

void TCPSocket::connect(const std::string& ip, int port) {
    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr);
    
    if (::connect(sockfd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        throw std::runtime_error("TCP connect failed");
    }
}



void TCPSocket::send(const std::string& data, MessageType messageType) {
    Message msg(messageType, data);
    std::string serialized = msg.serialize();
    
    if (::send(sockfd, serialized.c_str(), serialized.size(), 0) < 0) {
        throw std::runtime_error("TCP send failed");
    }
}

std::string TCPSocket::receive() {
    char buffer[1024];
    ssize_t bytesReceived = ::recv(sockfd, buffer, sizeof(buffer) - 1, 0);
    
    if (bytesReceived < 0) {
        throw std::runtime_error("TCP receive failed");
    }
    
    buffer[bytesReceived] = '\0';
    return std::string(buffer);
}

int TCPSocket::getSockfd() const noexcept {
    return sockfd;
}

// UDPSocket 实现
void UDPSocket::create() {
    sockfd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        throw std::runtime_error("Failed to create UDP socket");
    }
}

void UDPSocket::setServer(const std::string& ip, int port) {
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr);
}

// 已有的send方法保持不变
void UDPSocket::send(const std::string& data, MessageType messageType) {
    Message msg(messageType, data);
    std::string serialized = msg.serialize();

    // 发送消息
    ssize_t sentBytes = ::sendto(sockfd, serialized.c_str(), serialized.size(), 0,
                  (struct sockaddr*)&serverAddr, sizeof(serverAddr));
    
    if (sentBytes < 0) {
        throw std::runtime_error("UDP send failed: " + std::string(strerror(errno)));
    }
    
}

// ... existing code ...
std::string UDPSocket::receive() {
    const size_t bufferSize = 4096;
    std::vector<char> buffer(bufferSize); // 使用动态分配避免栈溢出风险
    sockaddr_in src{};
    socklen_t len = sizeof(src);
    
    ssize_t bytesReceived = ::recvfrom(sockfd, buffer.data(), bufferSize, 0,
                                       (sockaddr*)&src, &len);
    
    if (bytesReceived < 0)
        throw std::runtime_error("UDP receive failed");
    
    return std::string(buffer.data(), bytesReceived);

}
// ... existing code ...

int UDPSocket::getSockfd() const noexcept {
    return sockfd;
}


