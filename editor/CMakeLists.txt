# 定义编辑器。add_executable 不会展开通配符，要用 GLOB。
file(GLOB EDITOR_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_executable(editor ${EDITOR_SOURCES})

# 链接 engine
target_link_libraries(editor PRIVATE bedrock imgui)

