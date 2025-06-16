#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <string>
#include <memory>
#include <unordered_map>
#include <vector>
#include <sys/select.h>
#include <termios.h>

#include "Socket.h"
#include <vector>  // 确保包含vector
#include "Message.h"  // MessageType定义在Message.h中
#include "UIManager.h"
#include <iostream>  // 添加对iostream的包含
#include <mutex>     // 添加对mutex的包含

/**
 * @brief ChatClient类实现文件
 * 
 * 实现了聊天客户端的基本功能，包括：
 * - TCP和UDP协议通信
 * - 用户注册和登录
 * - 聊天消息发送和接收
 * - 联系人列表管理
 */
class ChatClient {
public:
    ChatClient(const std::string& serverIP, int tcpServerPort, int udpServerPort);
    ~ChatClient();

    void  login(const std::string& username, const std::string& password);
    void logout();
    void registerUser(const std::string& username, const std::string& password);
    void createGroup(const std::string& groupName);
    void joinGroup(const std::string& groupName);
    void quitGroup(const std::string& groupName);
    /**
     * @brief 运行客户端主循环
     * 
     * 启动客户端的主要功能循环，包括：
     * - 初始化用户界面
     * - 处理用户输入
     * - 管理消息收发
     * - 维护连接状态
     */
    void run();  // 启动消息循环和UI

    // 发送消息相关
    void sendMessage(const std::string& content,const MessageType type);
    void sendPrivateMessage(const std::string& target, const std::string& content);
    void sendGroupMessage(const std::string& group, const std::string& content);
    void requestContactList();
    void groupMemberList(const std::string& group);

    // 消息处理循环
    void messageLoop(); // 消息循环函数
    void handleIncomingMessage(const Message& message); // 处理传入消息

    // 获取在线用户列表
    const std::vector<std::string>& getOnlineUsers() const;
    
    // 获取群组列表
    const std::vector<std::string>& getGroupList() const;
    
    /**
     * @brief 显示联系人列表
     * 
     * 显示所有在线用户和可用群组的列表
     */
    void displayContacts() const;
    
    /**
     * @brief 检查用户是否有效
     * @param username 待检查的用户名
     * @return 如果用户有效返回true，否则返回false
     */
    bool isValidUser(const std::string& username) const;
    
    /**
     * @brief 检查群组是否有效
     * @param groupName 待检查的群组名称
     * @return 如果群组有效返回true，否则返回false
     */
    bool isValidGroup(const std::string& groupName) const;
    
private:
    std::string serverIP;
    int tcpServerPort;
    int udpServerPort;
    std::string username;
    std::string password;

    std::shared_ptr<TCPSocket> tcpSocket;
    std::shared_ptr<UDPSocket> udpSocket;
    std::unique_ptr<UIManager> uiManager;

    std::unordered_map<std::string, std::string> contacts;
    
    // 聊天对象列表
    std::vector<std::string> onlineUsers;  // 在线用户列表
    std::vector<std::string> groupList;    // 群组列表

    // 互斥锁
    mutable std::mutex onlineUsersMutex;
    mutable std::mutex groupListMutex;

    // 处理用户列表消息
    void parseUserList(const std::string& dataList);
    
};

#endif //CHATCLIENT_H
