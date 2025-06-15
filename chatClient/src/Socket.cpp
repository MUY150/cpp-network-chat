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

    //std::cout << "Sending message: " << serialized << std::endl;
    
    if (::send(sockfd, serialized.c_str(), serialized.size(), 0) < 0) {
        throw std::runtime_error("TCP send failed");
    }
}

std::string TCPSocket::receive() {
    // 存储接收的数据
    //std::cout << "【调试】TCPSocket::receive() 函数开始执行\n";
    std::string totalData;
    const int bufferSize = 1024;
    char buffer[bufferSize];
    
    // 获取消息头部所需的数据量
    static const size_t headerSize = sizeof(MessageHeader);
    
    // 第一次接收 - 至少接收消息头部
    ssize_t bytesReceived = ::recv(sockfd, buffer, headerSize, MSG_DONTWAIT); // 使用非阻塞标志
    if (bytesReceived < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // 非阻塞套接字没有可用数据时返回空字符串
            std::cerr << "[警告] TCP 连接无可用数据，稍后重试\n";
            return "";
        }
        throw std::runtime_error("TCP receive failed: " + std::string(strerror(errno)));
    }
    
    // 如果没有数据，直接返回空字符串（可能是连接关闭）
    if (bytesReceived == 0) {
        std::cerr << "[警告] TCP 连接已关闭，无数据可读\n";
        return "";
    }
    
    // 添加首次接收到的数据
    totalData.append(buffer, bytesReceived);
    
    // 如果已经接收到完整的头部，解析消息长度
    while (totalData.size() >= headerSize) {
        // 解析消息头部
        const MessageHeader* header = reinterpret_cast<const MessageHeader*>(totalData.c_str());
        size_t messageLength = header->getLength();
        
        // 计算还需要接收的数据量
        size_t remainingDataSize = messageLength - (totalData.size() - headerSize);
        
        // 如果还有数据需要接收
        while (remainingDataSize > 0) {
            size_t recvSize = (remainingDataSize > bufferSize) ? bufferSize : remainingDataSize;
            bytesReceived = ::recv(sockfd, buffer, recvSize, MSG_DONTWAIT);
            if (bytesReceived <= 0) {
                break;
            }
            totalData.append(buffer, bytesReceived);
            remainingDataSize -= bytesReceived;
        }
        
        // 如果无法继续接收更多数据，退出循环
        if (bytesReceived <= 0) {
            break;
        }
        
        // 如果当前消息已经完整，退出循环
        if (totalData.size() >= headerSize + messageLength) {
            break;
        }
    }
    //std::cout << "调试：函数 receive() 结束\n";
    return totalData;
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


