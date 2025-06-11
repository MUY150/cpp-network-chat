#ifndef UIMANAGER_H
#define UIMANAGER_H

#include <string>
#include <functional>

class ChatClient;
	enum class UIState {
    UNLOGGED_IN,
    LOGGED_IN,
    CHAT_ACTIVE,
    GROUP_CHAT_ACTIVE
};

class UIManager {
public:
    explicit UIManager(ChatClient& client);

    void start(); // 启动主循环
    void setState(UIState newState); // 改变状态
    void displayMainMenu(); // 显示主菜单
    void displayChatMenu(); // 显示聊天菜单
    void handleUserInput(const std::string& input); // 处理用户输入
    UIState getState() const; // 获取当前状态

private:
    ChatClient& m_client;
    UIState m_state;

    void onLoginSuccess();
    void onLogout();
};

#endif // UIMANAGER_H