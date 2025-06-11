#include "UIManager.h"
#include "ChatClient.h"
#include <iostream>
#include <sstream>

UIManager::UIManager(ChatClient& client) : m_client(client), m_state(UIState::UNLOGGED_IN) {}

void UIManager::setState(UIState newState) {
    m_state = newState;
    switch (m_state) {
        case UIState::UNLOGGED_IN:
            displayMainMenu();
            break;
        case UIState::LOGGED_IN:
            displayChatMenu();
            break;
        default:
            std::cout << "[系统] 当前状态: " << static_cast<int>(m_state) << "\n";
    }
}

void UIManager::displayMainMenu() {
    std::cout << "欢迎使用聊天系统\n";
    std::cout << "1. 登录\n2. 注册\n请选择: ";
}

void UIManager::displayChatMenu() {
    std::cout << "已登录。请选择操作:\n";
    std::cout << "1. 查看联系人\n2. 发起私聊\n3. 加入群聊\n4. 退出登录\n";
}

UIState UIManager::getState() const {
    return m_state;
}

void UIManager::handleUserInput(const std::string& input) {
    switch (m_state) {
        case UIState::UNLOGGED_IN: {
            int choice;
            try {
                choice = std::stoi(input);
            } catch (...) {
                std::cout << "请输入有效数字。\n";
                return;
            }

            if (choice == 1 || choice == 2) {
                std::string username, password;
                std::cout << "用户名: ";
                std::cin >> username;
                std::cout << "密码: ";
                std::cin >> password;

                if (choice == 1) {
                    m_client.login(username, password);
                        
                    
                } else {
                    m_client.registerUser(username, password);
                    
                }
            }
            break;
        }

        case UIState::LOGGED_IN: {
            int choice;
            try {
                choice = std::stoi(input);
            } catch (...) {
                std::cout << "请输入有效数字。\n";
                return;
            }

            switch (choice) {
                case 1:
                    std::cout << "联系人列表暂未实现。\n";
                    break;
                case 2:
                    std::cout << "请输入对方用户名: ";
                    // 后续实现发送私聊消息
                    break;
                case 3:
                    std::cout << "请输入群组名称: ";
                    // 后续实现加入群聊
                    break;
                case 4:
                    std::cout << "正在登出...\n";
                    m_client.logout();
                    setState(UIState::UNLOGGED_IN);
                    onLogout();
                    break;
                default:
                    std::cout << "无效的选择。\n";
            }
            break;
        }

        default:
            std::cout << "当前状态下无法处理输入。\n";
    }
}

void UIManager::onLoginSuccess() {
    // 可以在这里触发更新联系人列表等操作
}

void UIManager::onLogout() {
    // 清除本地会话等
}