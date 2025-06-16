#ifndef MESSAGE_H
#define MESSAGE_H

#include <string>
#include <cstdint>

// 网络协议中使用的消息类型枚举
enum class MessageType : uint32_t {
    REGISTER_REQUEST = 0x01,   // 注册请求
    REGISTER_RESPONSE,         // 注册响应
    LOGIN_REQUEST,             // 登录请求
    LOGIN_RESPONSE,            // 登录响应
    LOGOUT_REQUEST,            // 登出请求
    CHAT_MESSAGE,              // 聊天消息
    USER_JOINED,               // 用户加入通知
    USER_LIST,                 // 用户列表请求/响应
    PRIVATE_MESSAGE,           // 私人消息
    ERROR_MESSAGE,             // 错误消息
    SYSTEM_MESSAGE,            // 系统消息
    CREATE_GROUP_REQUEST,      // 创建群组请求
    CREATE_GROUP_RESPONSE,     // 创建群组响应
    ADD_GROUP_MEMBER_REQUEST,  // 加入群组成员请求  
    GROUP_MEMBER_LIST,            // 群组成员列表
    QUIT_GROUP_REQUEST,            //退出群组请求
};

// 消息头部结构，用于存储消息的元信息
class MessageHeader {
private:
    uint32_t magic;      // 魔数，用于标识协议
    MessageType type;    // 消息类型
    uint32_t length;     // 消息长度
    
public:
    // 构造函数：初始化消息头部
    explicit MessageHeader(MessageType msgType, uint32_t msgLength)
        : magic(0x12345678), type(msgType), length(msgLength) {}
    
    // 获取魔数
    uint32_t getMagic() const { return magic; }
    
    // 获取消息类型
    MessageType getType() const { return type; }
    
    // 获取消息长度
    uint32_t getLength() const { return length; }
};

// 消息类定义，用于封装网络通信数据
class Message {
private:
    MessageHeader header;
    std::string data;     // 消息负载数据
    
public:
    // 构造函数：使用MessageType枚举参数创建消息
   explicit Message(MessageType type, const std::string& data)
        : header(type, data.size()), data(data) {}
    
    // 序列化消息为字符串格式
    std::string serialize() const;
    
    // 反序列化输入字符串为Message对象
    static Message deserialize(const std::string& data);
    
    //  获取消息类型
    MessageType getType() const { return header.getType(); }

    // 获取消息内容
    const std::string& getData() const { return data; }
};

#endif // MESSAGE_H