# Dear ImGui (docking) + GLFW/OpenGL3 backends — vendored.
# The OpenGL3 backend uses its own bundled GL symbol loader
# (imgui_impl_opengl3_loader.h), independent of the app's GLAD loader.
add_library(imgui STATIC
    imgui.cpp
    imgui_draw.cpp
    imgui_tables.cpp
    imgui_widgets.cpp
    imgui_demo.cpp
    backends/imgui_impl_glfw.cpp
    backends/imgui_impl_opengl3.cpp)

target_include_directories(imgui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/backends)

target_link_libraries(imgui PUBLIC glfw)
