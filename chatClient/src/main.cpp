#include <iostream>
#include <memory>
#include "Message.h"
#include "UIManager.h"
#include "ChatClient.h"

int main() {
    try {
        // std::cout << "正在初始化ChatClient...\n";
        ChatClient client("127.0.0.1", 8081, 10424);  // 修改为服务器实际监听的端口号
        // std::cout << "ChatClient已初始化，服务器地址: 127.0.0.1, TCP端口: 8081, UDP端口: 10424\n";

        // 启动UI管理器
        client.run();  // UIManager 现在由 ChatClient 管理

    } catch (const std::exception& e) {
        // std::cerr << "错误: " << e.what() << "\n";
        return 1;
    }

    // std::cout << "聊天客户端退出\n";
    return 0;
}