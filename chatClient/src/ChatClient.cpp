#include "ChatClient.h"
#include "UIManager.h"
#include <iostream>
#include <stdexcept>
#include "Message.h"
#include "Socket.h"
#include <sstream>  // 添加sstream头文件
#include <unistd.h>   // 添加unistd.h以支持STDIN_FILENO
#include <vector>
#include <termios.h>
#include <fcntl.h>

// 添加 std 命名空间引用
using namespace std;


ChatClient::ChatClient(const std::string& serverIP, int tcpServerPort, int udpServerPort)
    : tcpSocket(std::make_shared<TCPSocket>())
    , udpSocket(std::make_shared<UDPSocket>())  // 直接创建UDPSocket
    , serverIP(serverIP)
    , tcpServerPort(tcpServerPort)
    , udpServerPort(udpServerPort)
    , username("")
    , password("")
    , uiManager(std::make_unique<UIManager>(*this)) {  // 初始化UIManager
    // 初始化TCP连接
    try {
        tcpSocket->create();
        TCPSocket* tcpSocketPtr = dynamic_cast<TCPSocket*>(tcpSocket.get());
        if (tcpSocketPtr) {
            tcpSocketPtr->connect(serverIP, tcpServerPort);
        } else {
            throw std::runtime_error("Failed to cast Socket to TCPSocket");
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize TCP connection: " << e.what() << "\n";
        throw;
    }

    // 初始化并验证UDP套接字
    try {
        UDPSocket* udpSocketPtr = dynamic_cast<UDPSocket*>(udpSocket.get());
        if (!udpSocketPtr) {
            throw std::runtime_error("Failed to create UDPSocket instance");
        }
        
        // 确保UDP套接字已创建
        udpSocketPtr->create();  // 显式创建UDP套接字
        udpSocketPtr->setServer(serverIP, udpServerPort);
        
        // 验证套接字描述符
        if (udpSocketPtr->getSockfd() < 0) {
            throw std::runtime_error("UDPSocket not created");
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize UDP socket: " << e.what() << "\n";
        throw;
    }
}

ChatClient::~ChatClient() = default;

void ChatClient::login(const std::string& username, const std::string& password) {
    this->username = username;
    this->password = password;

    // 发送登录请求（通过TCP）
    std::string request = username + " " + password;
    Message loginRequest(static_cast<uint32_t>(MessageType::LOGIN_REQUEST), request);
    
    TCPSocket* tcpSocketPtr = dynamic_cast<TCPSocket*>(tcpSocket.get());
    if (tcpSocketPtr) {
        tcpSocketPtr->send(loginRequest.serialize(), static_cast<uint32_t>(MessageType::LOGIN_REQUEST));
    }
}

void ChatClient::registerUser(const std::string& username, const std::string& password) {
    
        // 构建注册消息数据
        std::string data = username + " " + password;
        
        // 发送注册请求
        std::cout << "发送注册请求: " << data << "\n";
        
        // 修复UDP发送方法调用
        UDPSocket* udpSocketPtr = dynamic_cast<UDPSocket*>(udpSocket.get());
        if (udpSocketPtr) {
            udpSocketPtr->send(data, static_cast<uint32_t>(MessageType::REGISTER_REQUEST));
        }
        
}

void ChatClient::run() {
    if (uiManager) {
        uiManager->setState(UIState::UNLOGGED_IN);  // 初始状态为未登录
    }
    messageLoop();  // 启动消息循环
}

void ChatClient::logout() {
    // TODO: 实现登出逻辑，如发送登出请求给服务器
    std::cout << "用户已登出\n";
}

void ChatClient::send(const std::string& data, uint32_t messageType) const {
    // 根据消息类型选择传输协议
    if (messageType == static_cast<uint32_t>(MessageType::REGISTER_REQUEST) || 
        messageType == static_cast<uint32_t>(MessageType::REGISTER_RESPONSE)) {
        // 使用UDP发送注册相关消息
        UDPSocket* udpSocketPtr = dynamic_cast<UDPSocket*>(udpSocket.get());
        if (udpSocketPtr) {
            
            
            // 发送UDP消息
            udpSocketPtr->send(data, messageType);
        }
    } else {
        // 使用TCP发送其他消息
        TCPSocket* tcpSocketPtr = dynamic_cast<TCPSocket*>(tcpSocket.get());
        if (tcpSocketPtr) {
            tcpSocketPtr->send(data, messageType);
        }
    }
}

/**
 * 监听并处理各种消息的主循环
 * 该函数同时监听标准输入、TCP和UDP套接字的消息
 * 
 * 参数:
 * - 无
 * 
 * 返回值:
 * - 无，该函数为无限循环，直到发生异常或程序终止
 */
void ChatClient::messageLoop() {
    // 初始化文件描述符集合
    fd_set masterSet, readSet;
    FD_ZERO(&masterSet);
    FD_SET(STDIN_FILENO, &masterSet);

    // 将智能指针转换为原始指针，以便获取底层socket文件描述符
    TCPSocket* tcpSocketPtr = dynamic_cast<TCPSocket*>(tcpSocket.get());
    UDPSocket* udpSocketPtr = dynamic_cast<UDPSocket*>(udpSocket.get());

    // 验证套接字指针转换是否成功
    if (!tcpSocketPtr || !udpSocketPtr) {
        throw std::runtime_error("Failed to cast sockets");
    }

    // 获取TCP和UDP socket的文件描述符
    int tcpFd = tcpSocketPtr->getSockfd();
    int udpFd = udpSocketPtr->getSockfd();

    // 将TCP和UDP socket的文件描述符加入监控集合
    FD_SET(tcpFd, &masterSet);
    FD_SET(udpFd, &masterSet);
    // 确定最大的文件描述符编号
    int maxFd = (tcpFd > udpFd) ? tcpFd : udpFd;

    while (true) {
        // 每次循环都重置读取集合
        readSet = masterSet;

        // 使用select等待文件描述符上的活动
        int activity = select(maxFd + 1, &readSet, nullptr, nullptr, nullptr);
        if (activity < 0) {
            throw std::runtime_error("select error");
        }

        // 如果标准输入有活动，读取用户输入并发送消息
        if (FD_ISSET(STDIN_FILENO, &readSet)) {
            std::string input;
            std::getline(std::cin, input);
            
            // 使用UIManager处理用户输入
            if (uiManager) {
                uiManager->handleUserInput(input);
            }
        }

        // 如果TCP socket有活动，接收并处理消息
        if (FD_ISSET(tcpFd, &readSet)) {
            std::string chatMsg = tcpSocketPtr->receive();
            if (!chatMsg.empty()) {
                Message chatMessage = Message::deserialize(chatMsg);
                handleIncomingMessage(chatMessage);
            }
        }

        // 如果UDP socket有活动，接收并处理消息
        if (FD_ISSET(udpFd, &readSet)) {
            std::string udpMsg = udpSocketPtr->receive();
            
            if (!udpMsg.empty()) {
                Message udpMessage = Message::deserialize(udpMsg);
                
                handleIncomingMessage(udpMessage);
            }
        }
    }
}

void ChatClient::sendMessage(const std::string& input) {
    if (input == "/exit") {
        exit(0);
    } else {
        // 使用UIManager的状态机来决定如何处理消息
        if (uiManager && uiManager->getState() == UIState::LOGGED_IN) {
            // 在实际应用中，这里应该发送聊天消息
            TCPSocket* tcpSocketPtr = dynamic_cast<TCPSocket*>(tcpSocket.get());
            if (tcpSocketPtr) {
                tcpSocketPtr->send(input, static_cast<uint32_t>(MessageType::CHAT_MESSAGE));
            }
        }
    }
}

void ChatClient::handleIncomingMessage(const Message& message) {
    // 处理不同类型的消息
    switch(message.getType()) {
        case static_cast<uint32_t>(MessageType::REGISTER_RESPONSE): {
            // 处理注册响应
            std::string response = message.getData();
            if (response == "REGISTER_SUCCESS") {
                std::cout << "注册成功！" << std::endl;
                uiManager->setState(UIState::UNLOGGED_IN);
            } else {
                std::cerr << "注册失败: " << response << std::endl;
                uiManager->setState(UIState::UNLOGGED_IN);
            }
            break;
        }
        case static_cast<uint32_t>(MessageType::LOGIN_RESPONSE): {
            // 处理登录响应
            std::string response = message.getData();
            if (response == "LOGIN_SUCCESS") {
                std::cout << "登录成功！" << std::endl;
               uiManager->setState(UIState::LOGGED_IN);
            } else {
                std::cerr << "登录失败: " << response << std::endl;
                uiManager->setState(UIState::UNLOGGED_IN);
            }
            break;
        }
        case static_cast<uint32_t>(MessageType::CHAT_MESSAGE): {
            // 处理聊天消息
            std::cout << "收到消息: " << message.getData() << std::endl;
            break;
        }
        default:
            std::cerr << "未知消息类型: " << message.getType() << std::endl;
    }
}