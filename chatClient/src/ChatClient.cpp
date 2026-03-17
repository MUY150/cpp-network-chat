#include "ChatClient.h"  // 包含ChatClient类的声明
#include "Message.h"     // 包含消息类头文件
#include "Socket.h"      // 包含套接字相关类的声明
#include "UIManager.h"   // 包含UI管理类的声明

#include <sstream>       // 用于字符串流处理
#include <stdexcept>     // 用于异常处理
#include <cstring>       // 用于C风格字符串处理
#include <poll.h>        // poll API
#include <algorithm>     // 用于标准算法函数
#include <iostream>      // 用于输入输出
#include <chrono>        // 用于时间测量
#include <limits>        // 用于数值限制
#include <mutex>         // 用于互斥锁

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
   
    
    TCPSocket* tcpSocketPtr = dynamic_cast<TCPSocket*>(tcpSocket.get());
    if (tcpSocketPtr) {
        tcpSocketPtr->send(request, (MessageType::LOGIN_REQUEST));
    }
}

void ChatClient::registerUser(const std::string& username, const std::string& password) {
    
        // 构建注册消息数据
        std::string data = username + " " + password;
        
        
        
        // 修复UDP发送方法调用
        UDPSocket* udpSocketPtr = dynamic_cast<UDPSocket*>(udpSocket.get());
        if (udpSocketPtr) {
            udpSocketPtr->send(data, (MessageType::REGISTER_REQUEST));
        }
        
}

void ChatClient::run() {
    if (uiManager) {
        uiManager->setState(UIState::UNLOGGED_IN);  // 初始状态为未登录
        uiManager->displayMenu();
    }
    
    // 启动消息循环
    messageLoop();
}

void ChatClient::logout() {
    // 发送登出请求（通过TCP）
    std::string request = username;
    TCPSocket* tcpSocketPtr = dynamic_cast<TCPSocket*>(tcpSocket.get());
    if (tcpSocketPtr) {
        tcpSocketPtr->send(request, MessageType::LOGOUT_REQUEST);
    }
    
    // 清除本地登录信息
    this->username = "";
    this->password = "";
    
    std::cout << "用户已登出\n";
}

void ChatClient::requestContactList() {
    // 发送请求联系人列表的消息
    Message request(MessageType::USER_LIST, "REQUEST_CONTACTS");
    TCPSocket* tcpSocketPtr = dynamic_cast<TCPSocket*>(tcpSocket.get());
    if (tcpSocketPtr) {
        
        tcpSocketPtr->send(request.serialize(), MessageType::USER_LIST);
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
// ... existing code ...
void ChatClient::messageLoop() {
    while (true) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(0, &readfds);

        int tcpFd = tcpSocket->getSockfd();
        FD_SET(tcpFd, &readfds);

        int udpFd = udpSocket->getSockfd();
        FD_SET(udpFd, &readfds);

        int max_fd = std::max<int>(std::max(tcpFd, udpFd), 0);

        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 100000;

        int activity = select(max_fd + 1, &readfds, nullptr, nullptr, &timeout);
        if (activity < 0) {
            throw std::runtime_error("Select failed");
        }
        if (activity == 0) {
            continue;
        }

        if (FD_ISSET(0, &readfds)) {
            std::string input;
            std::getline(std::cin, input);
            if (uiManager) {
                uiManager->handleUserInput(input);
            }
        } 

        if (FD_ISSET(tcpFd, &readfds)) {
            std::string msg = tcpSocket->receive();
            if (!msg.empty()) {
                try {
                    Message message = Message::deserialize(msg);
                    
                    handleIncomingMessage(message);
                } catch (const std::exception& e) {
                    std::cerr << "Message deserialization error: " << e.what() << std::endl;
                }
            } 
        }

        if (FD_ISSET(udpFd, &readfds)) {
            std::string msg = udpSocket->receive();
            if (!msg.empty()) {
                try {
                    Message message = Message::deserialize(msg);
                    handleIncomingMessage(message);
                } catch (const std::exception& e) {
                    std::cerr << "Message deserialization error: " << e.what() << std::endl;
                }
            }
        }
    }
}

void ChatClient::handleIncomingMessage(const Message& message) {
    // 处理不同类型的消息
    switch(message.getType()) {
        
        case MessageType::SYSTEM_MESSAGE: {
            // 处理系统消息
            std::cout << "系统消息: " << message.getData() << std::endl;
            break;
        }
        case MessageType::CHAT_MESSAGE: {
            // 解析消息内容，格式应为：群名 用户名: 内容
            std::string rawData = message.getData();
            size_t colonPos = rawData.find(": ");
            if (colonPos != std::string::npos) {
                // 提取用户名部分
                std::string userAndGroup = rawData.substr(0, colonPos);
                std::string messageContent = rawData.substr(colonPos + 2);
                
                // 查找用户名和群组名的分隔符
                size_t spacePos = userAndGroup.find(' ');
                if (spacePos != std::string::npos) {
                    // 同时包含群组名和用户名
                    std::string groupName = userAndGroup.substr(0, spacePos);
                    std::string senderName = userAndGroup.substr(spacePos + 1);
                    std::cout << "[群组: " << groupName << "] " << senderName << ": " << messageContent << std::endl;
                } else {
                    // 只包含用户名
                    std::cout << "【群消息】 " << userAndGroup << " : " << messageContent << std::endl;
                }
            } else {
                // 格式不正确的情况
                std::cout << "收到消息: " << rawData << std::endl;
            }
            break;
        }
        case MessageType::PRIVATE_MESSAGE: {
            // 处理私人消息，格式为：发送者 消息内容
            std::string rawData = message.getData();
            size_t firstSpace = rawData.find(' ');
            if (firstSpace != std::string::npos) {
                std::string sender = rawData.substr(0, firstSpace);
                std::string content = rawData.substr(firstSpace + 1);
                    
                std::cout << "[私聊] 来自 " << sender << ": " << content << std::endl;
            } else {
                std::cout << "收到私人消息: " << rawData << std::endl;
            }
            break;
        }
        case MessageType::REGISTER_RESPONSE: {
            // 处理注册响应消息
            std::cout << "注册响应: " << message.getData() << std::endl;
            
            // 解析注册结果
            if (message.getData().find("REGISTER_SUCCESS") != std::string::npos) {
                std::cout << "注册成功！请登录继续\n";
                uiManager->setState(UIState::UNLOGGED_IN);
                uiManager->displayMenu();
            } else {
                std::cout << "注册失败，请重试\n";
            }
            break;
        }
        case MessageType::LOGIN_RESPONSE: {
            // 处理登录响应消息
            std::cout << "登录响应: " << message.getData() << std::endl;
            
            // 解析登录结果
            if (message.getData().find("LOGIN_SUCCESS") != std::string::npos) {
                std::cout << "登录成功！\n";
                uiManager->setState(UIState::LOGGED_IN);
                uiManager->displayMenu();
            } else {
                std::cout << "登录失败，请重试\n";
            }
            break;
        }
        case MessageType::USER_LIST: {
            // 处理用户列表消息
            parseUserList(message.getData());
            displayContacts();
            uiManager->displayMenu();
            break;
        }
        case MessageType::CREATE_GROUP_RESPONSE: {
            // 处理创建群组响应消息
            
            std::cout << "群组创建成功\n";
           
            uiManager->setState(UIState::GROUP_CHAT_ACTIVE);
            uiManager->displayGroupChatInterface(uiManager->getCurrentChatTarget());
            break;
        }
        case MessageType::GROUP_MEMBER_LIST: {
            // 处理用户加入群组消息
            std::cout << "群组成员： " << message.getData() << std::endl;
            break;
        case MessageType::ERROR_MESSAGE: {
            // 处理错误消息
            std::cout << "错误消息： " << message.getData() << std::endl;
            break;
        }
        }
        
        default:
            std::cerr << "未知的消息类型: " << static_cast<int>(message.getType()) << std::endl;
    }
}




void ChatClient::sendPrivateMessage(const std::string& target, const std::string& content) {
    // 构建私人消息，格式为：目标 用户名: 内容
    std::string messageData = target + " " + content;
    sendMessage(messageData, MessageType::PRIVATE_MESSAGE);
}

// 获取在线用户列表
const std::vector<std::string>& ChatClient::getOnlineUsers() const {
    return onlineUsers;
}

// 获取群组列表
const std::vector<std::string>& ChatClient::getGroupList() const {
    return groupList;
}

// 解析用户列表数据
void ChatClient::parseUserList(const std::string& dataList) {
    // 清空现有列表
    onlineUsers.clear();
    groupList.clear();
    
    std::istringstream stream(dataList);
    std::string line;
    
    while (std::getline(stream, line)) {
        if (line.empty()) {
            continue;  // 跳过空行
        }
        
        if (line == "USERS:") {
            // 开始解析在线用户列表
            while (std::getline(stream, line) && !line.empty() && line != "GROUPS:") {
                if (!line.empty()) {
                    onlineUsers.push_back(line);
                }
            }
        } 
        
        if (line == "GROUPS:") {
            // 开始解析群组列表
            while (std::getline(stream, line) && !line.empty()) {
                if (!line.empty()) {
                    groupList.push_back(line);
                }
            }
        }
    }
}

// 显示当前联系人列表
void ChatClient::displayContacts() const {
    std::cout << "\n当前可用聊天对象：" << std::endl;
    
    std::cout << "在线用户：";
    if (onlineUsers.empty()) {
        std::cout << "无" << std::endl;
    } else {
        for (const auto& user : onlineUsers) {
            std::cout << " " << user;
        }
        std::cout << std::endl;
    }
    
    std::cout << "群组：";
    if (groupList.empty()) {
        std::cout << "无" << std::endl;
    } else {
        for (const auto& group : groupList) {
            std::cout << " " << group;
        }
        std::cout << std::endl;
    }
}

// 发送群组消息
void ChatClient::sendGroupMessage(const std::string& groupName, const std::string& content) {
    // 构建群组消息内容 目标群组名:消息内容
    std::string messageData =  groupName + ":" + content;
    sendMessage(messageData, MessageType::CHAT_MESSAGE);
}

// 检查是否是有效的用户
bool ChatClient::isValidUser(const std::string& username) const {
    return std::find(onlineUsers.begin(), onlineUsers.end(), username) != onlineUsers.end();
}

// 检查是否是有效的群组
bool ChatClient::isValidGroup(const std::string& groupName) const {
    return std::find(groupList.begin(), groupList.end(), groupName) != groupList.end();
}

// 创建群组
void ChatClient::createGroup(const std::string& groupName) {
    // 构建群组创建请求
   
    sendMessage(groupName,MessageType::CREATE_GROUP_REQUEST);
}

void ChatClient::sendMessage(const std::string& content,const MessageType type){
    // 发送消息
    tcpSocket->send(content, type);
}


void ChatClient::groupMemberList(const std::string& group){
    // 构建群组成员列表请求
    sendMessage(group,MessageType::GROUP_MEMBER_LIST);
}
void ChatClient::quitGroup( const std::string&gruopName){
    sendMessage(gruopName,MessageType::QUIT_GROUP_REQUEST);
}

void ChatClient::joinGroup(const std::string& groupName){
    sendMessage(groupName,MessageType::ADD_GROUP_MEMBER_REQUEST);
}