#ifndef SOCKET_H
#define SOCKET_H

#include <string>
#include <memory>
#include <cstdint>
#include <sys/socket.h>  // 添加 sockaddr 结构体定义所需的头文件
#include <netinet/in.h>   // 添加 sockaddr_in 结构体定义所需的头文件
#include <unistd.h>       // 添加此行，引入 close 函数声明
#include "Message.h"
class Socket {
protected:
    int sockfd;  // 套接字描述符
    
public:
    Socket() : sockfd(-1) {}
    virtual ~Socket() { if (sockfd != -1) close(sockfd); }
    
    virtual void create() = 0;
    virtual int getSockfd() const noexcept { return sockfd; }
};

// UDPSocket 类定义
class UDPSocket : public Socket {
private:
    sockaddr_in serverAddr;
public:
    void create() override;
    
    void send(const std::string& data, MessageType messageType);
    std::string receive() ;
    int getSockfd() const noexcept override;
    void setServer(const std::string& ip, int port);
};

// 在Socket.h中添加TCPSocket的定义
class TCPSocket : public Socket {
public:
    void create() override;
    void connect(const std::string& ip, int port);
    void send(const std::string& data, MessageType messageType);
    std::string receive();
    int getSockfd() const noexcept override;
};

#endif //SOCKET_H