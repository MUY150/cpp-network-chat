# C++ Network Chat System

基于 C++ 实现的网络聊天系统，支持 TCP/UDP 双协议通信。

## 功能特性

- **双协议支持**：TCP 用于实时聊天，UDP 用于注册请求
- **用户管理**：注册、登录、在线状态跟踪
- **消息功能**：广播消息、私聊消息
- **群组管理**：创建群组、加入/退出群组、群组聊天
- **并发处理**：服务器多线程 + 客户端 poll 多路复用
- **数据持久化**：MySQL 数据库存储用户信息

## 目录结构

```
├── chatClient/          # 客户端代码
│   ├── include/         # 头文件
│   ├── src/             # 源文件
│   └── CMakeLists.txt   # CMake 配置
├── chatServer/          # 服务器端代码
│   ├── include/         # 头文件
│   ├── src/             # 源文件
│   ├── dao/             # 数据访问层
│   └── CMakeLists.txt   # CMake 配置
└── README.md
```

## 快速开始

### 环境要求

- C++17 或更高版本
- CMake 3.16+
- MySQL 开发库（服务器端）
- POSIX socket 库

### 构建服务器

```bash
cd chatServer
mkdir build && cd build
cmake ..
make
```

### 构建客户端

```bash
cd chatClient
mkdir build && cd build
cmake ..
make
```

### 运行

```bash
# 启动服务器
./chatserver

# 启动客户端
./chatClient
```

## 技术栈

- **语言**：C++17
- **构建工具**：CMake
- **数据库**：MySQL
- **网络**：TCP/UDP Socket
- **并发模型**：多线程 + poll 多路复用

## License

MIT
