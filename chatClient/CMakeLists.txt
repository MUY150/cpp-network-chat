cmake_minimum_required(VERSION 3.10)
project(ChatClient)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_LIBRARIES "-lpthread")

include_directories(include)

file(GLOB SOURCES "src/*.cpp")

add_executable(chatClient ${SOURCES})
target_link_libraries(chatClient PRIVATE pthread)