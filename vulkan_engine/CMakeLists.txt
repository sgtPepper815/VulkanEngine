
add_executable(${PROJECT_NAME}
    main.cpp
    "application/application.h" 
    "application/application.cpp" 
    "vulkan/vulkan_context.h" 
    "vulkan/vulkan_context.cpp" "shader/shader_loader.h")

find_package(Vulkan REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Vulkan::Vulkan)

add_subdirectory(external/glfw-3.5.1)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw)

configure_file(shader/vert.spv vert.spv COPYONLY)
configure_file(shader/frag.spv frag.spv COPYONLY)

add_custom_command(TARGET vulkan_engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/vulkan_engine/shader/vert.spv"
        "${CMAKE_SOURCE_DIR}/vulkan_engine/shader/frag.spv"
        "$<TARGET_FILE_DIR:vulkan_engine>"
)
