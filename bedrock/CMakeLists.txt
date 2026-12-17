set(BEDROCK_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
file(GLOB BEDROCK_SOURCES CONFIGURE_DEPENDS ${BEDROCK_SOURCE_DIR}/*.cpp)
file(GLOB BEDROCK_EVENT_SOURCES CONFIGURE_DEPENDS ${BEDROCK_SOURCE_DIR}/event/*.cpp)
file(GLOB BEDROCK_IMGUI_SOURCES CONFIGURE_DEPENDS ${BEDROCK_SOURCE_DIR}/imgui/*.cpp)
file(GLOB_RECURSE BEDROCK_RENDER_SOURCES CONFIGURE_DEPENDS ${BEDROCK_SOURCE_DIR}/render/*.cpp)
file(GLOB_RECURSE BEDROCK_PLATFORM_SOURCES CONFIGURE_DEPENDS ${BEDROCK_SOURCE_DIR}/platform/*.cpp)
file(GLOB_RECURSE BEDROCK_ASSET_SOURCES CONFIGURE_DEPENDS ${BEDROCK_SOURCE_DIR}/asset/*.cpp)
file(GLOB_RECURSE BEDROCK_FILE_SOURCES CONFIGURE_DEPENDS ${BEDROCK_SOURCE_DIR}/file/*.cpp)
add_library(bedrock SHARED
    ${BEDROCK_SOURCES}
    ${BEDROCK_EVENT_SOURCES}
    ${BEDROCK_IMGUI_SOURCES}
    ${BEDROCK_RENDER_SOURCES}
    ${BEDROCK_PLATFORM_SOURCES}
    ${BEDROCK_ASSET_SOURCES}
    ${BEDROCK_FILE_SOURCES}
)

include(cmake/BedrockDeps.cmake)
target_compile_definitions(bedrock PRIVATE GLFW_INCLUDE_NONE)

add_subdirectory(vendor/glad)

target_include_directories(bedrock PUBLIC include)
target_include_directories(bedrock PRIVATE ${BEDROCK_SOURCE_DIR})
target_include_directories(bedrock PUBLIC ${spdlog_SOURCE_DIR}/include)

target_link_libraries(bedrock PUBLIC glm PRIVATE glfw glad imgui stb_image)
if(APPLE)
    target_link_libraries(bedrock PRIVATE "-framework CoreServices")
endif()
