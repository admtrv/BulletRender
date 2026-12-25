# CMakeLists.txt

# gcc fails on cocoa headers
if(APPLE)
    set(CMAKE_OBJC_COMPILER /usr/bin/clang CACHE FILEPATH "")
    enable_language(OBJC)
endif()

# glad
add_library(glad STATIC glad/src/glad.c)
target_include_directories(glad PUBLIC glad/include)

# glfw, wayland through xwayland
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(GLFW_LIBRARY_TYPE STATIC CACHE STRING "" FORCE)
add_subdirectory(glfw)

if(APPLE)
    get_target_property(GLFW_SOURCES glfw SOURCES)
    list(FILTER GLFW_SOURCES INCLUDE REGEX "\\.c$")
    list(TRANSFORM GLFW_SOURCES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/glfw/src/)
    set_source_files_properties(${GLFW_SOURCES} TARGET_DIRECTORY glfw PROPERTIES LANGUAGE OBJC)
endif()

# imgui
add_library(imgui STATIC
    imgui/imgui.cpp
    imgui/imgui_demo.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp
    imgui/backends/imgui_impl_glfw.cpp
    imgui/backends/imgui_impl_opengl3.cpp
    imgui/misc/cpp/imgui_stdlib.cpp
)
target_include_directories(imgui PUBLIC imgui imgui/misc/cpp)
target_link_libraries(imgui PUBLIC glfw)

# glfw without cocoa headers, only types it needs
if(APPLE)
    set_source_files_properties(imgui/backends/imgui_impl_glfw.cpp PROPERTIES
        COMPILE_DEFINITIONS "GLFW_NATIVE_INCLUDE_NONE;CGDirectDisplayID=uint32_t"
        COMPILE_OPTIONS "-include;objc/objc.h")
endif()

# tinyobjloader
add_library(tinyobjloader STATIC tinyobjloader/tiny_obj_loader.cc)
target_include_directories(tinyobjloader PUBLIC tinyobjloader)

# stb
add_library(stb STATIC stb/stb_image.cpp stb/stb_truetype.cpp)
target_include_directories(stb PUBLIC stb)
