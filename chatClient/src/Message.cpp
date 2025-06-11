
#include "../include/Message.h"

// 标准库头文件
#include <stdexcept>  // 支持std::runtime_error



// 实现Message类的序列化
std::string Message::serialize() const {

    return std::string(reinterpret_cast<const char*>(&header), sizeof(header)) + data;
}

// 实现Message类的反序列化
Message Message::deserialize(const std::string& data) {
    if (data.size() < sizeof(MessageHeader)) {
        throw std::runtime_error("Invalid message size");
    }
    
    const MessageHeader* header = reinterpret_cast<const MessageHeader*>(data.data());
    
    if (header->getMagic() != 0x12345678) {
        throw std::runtime_error("Invalid message magic");
    }
    
    if (data.size() < sizeof(MessageHeader) + header->getLength()) {
        throw std::runtime_error("Incomplete message");
    }
    
    std::string payload = data.substr(sizeof(MessageHeader), header->getLength());
    return Message(header->getType(), payload);
}
