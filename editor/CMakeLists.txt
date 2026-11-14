# 定义编辑器
add_executable(editor src/main.cpp)

# 链接 engine
target_link_libraries(editor PRIVATE bedrock)

