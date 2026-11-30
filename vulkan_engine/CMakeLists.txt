
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/vulkan/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/vulkan/*.cpp"
)

add_executable(vulkan_engine ${ENGINE_SOURCES})

target_include_directories(vulkan_engine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/shader
)

find_package(Vulkan REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Vulkan::Vulkan)

add_subdirectory(external/glfw-3.5.1)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw)

add_custom_command(TARGET vulkan_engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/vulkan_engine/assets/shader/vert.spv"
        "${CMAKE_SOURCE_DIR}/vulkan_engine/assets/shader/frag.spv"
        "$<TARGET_FILE_DIR:vulkan_engine>"
)
