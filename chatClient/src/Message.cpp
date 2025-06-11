
#include "../include/Message.h"

// 标准库头文件
#include <stdexcept>  // 支持std::runtime_error

Message::Message(MessageType msgType, const std::string& msgData)
    : header(msgType, msgData.size()), data(msgData) {
    // 构造函数实现：初始化消息头部和数据
}

// 实现Message类的序列化
std::string Message::serialize() const {
    // 序列化消息头部和数据
    std::string buffer;
    buffer.reserve(header.getLength() + sizeof(MessageHeader));
    
    // 添加消息头部
    buffer.append(reinterpret_cast<const char*>(&header), sizeof(header));
    // 添加消息内容
    buffer.append(data);
    
    return buffer;
}

// 实现Message类的反序列化
Message Message::deserialize(const std::string& data) {
    if (data.size() < sizeof(MessageHeader)) {
        throw std::runtime_error("Invalid message size");
    }
    
    // 提取头部
    const MessageHeader* header = 
        reinterpret_cast<const MessageHeader*>(data.data());
    
    if (header->getMagic() != 0x12345678) {
        throw std::runtime_error("Invalid message magic");
    }
    
    if (data.size() < sizeof(MessageHeader) + header->getLength()) {
        throw std::runtime_error("Incomplete message");
    }
    
    // 提取消息内容
    std::string payload = data.substr(sizeof(MessageHeader), header->getLength());
    return Message(header->getType(), payload);
}
