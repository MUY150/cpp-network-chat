#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <string>
#include <memory>
#include <unordered_map>
#include <vector>
#include <sys/select.h>
#include <termios.h>

#include "Socket.h"
#include "Message.h"
#include "UIManager.h"

class ChatClient {
public:
    ChatClient(const std::string& serverIP, int tcpServerPort, int udpServerPort);
    ~ChatClient();

    void  login(const std::string& username, const std::string& password);
    void logout();
    void registerUser(const std::string& username, const std::string& password);
    void run();  // 启动消息循环和UI

    // 发送消息相关
    void sendMessageToServer(const Message& msg);
    void sendPrivateMessage(const std::string& target, const std::string& content);
    void sendGroupMessage(const std::string& group, const std::string& content);
    void requestContactList();

    // 消息处理循环
    void messageLoop();
    void handleIncomingMessage(const Message& message);
    void sendMessage(const std::string& input);
    void send(const std::string& data, uint32_t messageType) const;

private:
    std::string serverIP;
    int tcpServerPort;
    int udpServerPort;
    std::string username;
    std::string password;

    std::shared_ptr<Socket> tcpSocket;
    std::shared_ptr<Socket> udpSocket;
    std::unique_ptr<UIManager> uiManager;

    std::unordered_map<std::string, std::string> contacts;
};

#endif //CHATCLIENT_H
