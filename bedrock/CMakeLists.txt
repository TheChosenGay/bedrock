add_library(bedrock SHARED src/engine.cpp)

include(cmake/BedrockDeps.cmake)

target_include_directories(bedrock PUBLIC include)
target_link_libraries(bedrock PRIVATE glfw)
target_compile_definitions(bedrock PRIVATE GLFW_INCLUDE_NONE)