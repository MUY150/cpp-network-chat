#include "UIManager.h"
#include "ChatClient.h"
#include <iostream>
#include <sstream>
#include <vector>
#include <limits>

UIManager::UIManager(ChatClient& client) : m_client(client), m_state(UIState::UNLOGGED_IN) {}

void UIManager::setState(UIState newState) {
    m_state = newState;
}
void UIManager::displayMenu() { 
    switch (m_state) {
    case UIState::UNLOGGED_IN:{
        displayMainMenu();
        break;
    }
        
    case UIState::LOGGED_IN:{
        displayChatMenu();
        break;
    }
        
    default:
        break;
    }
}
void UIManager::displayMainMenu() {
    std::cout << "\n==============================" << std::endl
    << "欢迎使用分布式聊天系统" << std::endl
    << "==============================" << std::endl
    <<"1. 登录" << std::endl
    << "2. 注册" << std::endl
    << "0. 退出系统" << std::endl
    << "==============================" << std::endl
    << "请选择(1/2/0): ";
}

void UIManager::displayChatMenu() {
    std::cout << "\n========= 聊天主菜单 =========" << std::endl;
    std::cout << "1. 查看当前在线联系人" << std::endl;
    std::cout << "2. 发起私聊" << std::endl;
    std::cout << "3. 加入群聊" << std::endl;
    std::cout << "4. 创建群组" << std::endl;
    std::cout << "0. 退出登陆" << std::endl;
    std::cout << "==============================" << std::endl;
    std::cout << "请选择(1/2/3/4/0): ";
}

void UIManager::displayContacts(const std::vector<std::string>& onlineUsers, const std::vector<std::string>& groupList) {
    std::cout << "\n当前可用聊天对象：" << std::endl;
    
    std::cout << "在线用户：";
    if (onlineUsers.empty()) {
        std::cout << "空空如也" << std::endl;
    } else {
        for (size_t i = 0; i < onlineUsers.size(); ++i) {
            std::cout << " [" << i+1 << "] " << onlineUsers[i] << std::endl;
        }
    }
    
    std::cout << "群组：";
    if (groupList.empty()) {
        std::cout << "暂无可用群组" << std::endl;
    } else {
        for (size_t i = 0; i < groupList.size(); ++i) {
            std::cout << " [" << i+1 << "] " << groupList[i] << std::endl;
        }
    }
}

void UIManager::displayPrivateChatInterface(const std::string& contact) {
    std::cout << "\n==================================" << std::endl;
    std::cout << "与 [" << contact << "] 的私聊窗口" << std::endl;
    std::cout << "==================================" << std::endl;
    std::cout << "输入消息 (发送: 回车 | 返回: \\q): " << std::endl;
}

void UIManager::displayGroupChatInterface(const std::string& group) {
    std::cout << "\n==============================" << std::endl
         << "群组聊天界面 - 群组: " << group << std::endl
         << "==============================" << std::endl
         << "输入消息并按回车发送，输入\"/back\"返回主菜单" << std::endl;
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
                displayMainMenu();
                // 重置状态以重新显示菜单
                setState(UIState::UNLOGGED_IN);
                return;
            }

            switch (choice) {
                case 0:
                    std::cout << "感谢使用聊天系统，再见！\n";
                    exit(0);
                case 1: {
                    std::string username, password;
                    std::cout << "用户名: ";
                    std::cin >> username;
                    std::cout << "密码: ";
                    std::cin >> password;
                    
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    
                    m_client.login(username, password);
                    break;
                }
                case 2: {
                    std::string username, password;
                    std::cout << "用户名: ";
                    std::cin >> username;
                    std::cout << "密码: ";
                    std::cin >> password;
                    
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    
                    m_client.registerUser(username, password);
                    std::cout << "注册成功！请登录继续\n" << std::endl;
                    setState(UIState::UNLOGGED_IN);
                    break;
                }
                default:
                    std::cout << "无效的选择，请重新输入。\n";
                    displayMainMenu();
            }
            break;
        }

        case UIState::LOGGED_IN: {
            int choice;
            // 提前声明所有可能需要的变量
            std::string targetNum, groupNum;
            int targetIndex = 0, groupIndex = 0;
            
            try {
                choice = std::stoi(input);
                std::cout << "[调试] 收到用户选择: " << choice << "，当前状态: " << static_cast<int>(m_state) << std::endl;
                
                switch (choice) {
                    case 1: {
                        m_client.requestContactList();
                        
                        break;
                    }
                    
                    case 2: {
                        const auto& updatedOnlineUsers = m_client.getOnlineUsers();
                        const auto& updatedGroupList = m_client.getGroupList();
                        
                        displayContacts(updatedOnlineUsers, updatedGroupList);
                        
                        std::cout << "请选择私聊对象编号: ";
                        std::string targetNum;
                        std::cin >> targetNum;
                        
                        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                        
                        try {
                            int targetIndex = std::stoi(targetNum);
                            
                            if (targetIndex > 0 && targetIndex <= static_cast<int>(updatedOnlineUsers.size())) {
                                const std::string& targetUser = updatedOnlineUsers[targetIndex - 1];
                                displayPrivateChatInterface(targetUser);
                                setState(UIState::CHAT_ACTIVE);
                                m_currentChatTarget = targetUser;
                            } else {
                                std::cout << "错误：选择无效\n";
                                displayChatMenu();
                            }
                        } catch (...) {
                            std::cout << "错误：请输入有效的数字编号\n";
                            displayChatMenu();
                        }
                        break;
                    }
                    
                    case 3: {
                        m_client.requestContactList();
                        const auto& updatedOnlineUsers = m_client.getOnlineUsers();
                        const auto& updatedGroupList = m_client.getGroupList();
                        
                        //displayContacts(updatedOnlineUsers, updatedGroupList);
                        
                        std::cout << "请选择群组编号: ";
                        std::string groupNum;
                        std::cin >> groupNum;
                        
                        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                        
                        try {
                            int groupIndex = std::stoi(groupNum);
                            
                            if (groupIndex > 0 && groupIndex <= static_cast<int>(updatedGroupList.size())) {
                                const std::string& groupName = updatedGroupList[groupIndex - 1];
                                //向服务器发送加入群组请求
                                m_client.joinGroup(groupName);
                                displayGroupChatInterface(groupName);
                                setState(UIState::GROUP_CHAT_ACTIVE);
                                m_currentChatTarget = groupName;
                            } else {
                                std::cout << "错误：选择无效\n";
                                displayChatMenu();
                            }
                        } catch (...) {
                            std::cout << "错误：请输入有效的数字编号\n";
                            displayChatMenu();
                        }
                        break;
                    }
                    case 4: {
                        // 创建新群组
                        std::string groupName;
                        std::cout << "请输入新群组名称: ";
                        std::cin >> groupName;
                        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                        
                        m_client.createGroup(groupName);
                        m_currentChatTarget = groupName;
                        std::cout << "已发送群组创建请求: " << groupName << std::endl;
                        break;
                    }
                    
                    case 0: {
                        setState(UIState::UNLOGGED_IN);
                        onLogout();
                        displayMainMenu();
                        break;
                    }
                    
                    
                    
                    default:
                        std::cout << "无效的选择，请重新输入。\n";
                        displayChatMenu();
                }
            } catch (...) {
                std::cout << "请输入有效数字。\n";
                displayChatMenu();
            }
            
            break;
        }

        case UIState::CHAT_ACTIVE: {
            if (input == "\\q") {
                setState(UIState::LOGGED_IN);
                displayMenu();
            } else if (!input.empty()) {
                // 发送私人消息给当前聊天目标
                m_client.sendPrivateMessage(m_currentChatTarget, input);
                std::cout << "你发送了私聊消息: " << input << std::endl;
            }
            break;
        }
        case UIState::GROUP_CHAT_ACTIVE: {
                if (input == "\\q") {
                    setState(UIState::LOGGED_IN);
                    //向服务器发送退出群聊请求
                    m_client.quitGroup(m_currentChatTarget);
                    m_currentChatTarget.clear();
                    displayMenu();
                } else if (!input.empty()) {
                    // 发送群组消息
                    m_client.sendGroupMessage(m_currentChatTarget, input);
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
    m_currentChatTarget.clear();
    //发送登出请求
    m_client.logout();
}
std::string UIManager::getCurrentChatTarget()const{
    return m_currentChatTarget;
}