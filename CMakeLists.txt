# CMakeLists.txt

cmake_minimum_required(VERSION 3.22)
project(BulletRender)

set(CMAKE_CXX_STANDARD 20)

# address sanitizer
option(SANITIZE "enable AddressSanitizer with extended checks" OFF)

if(SANITIZE)
    message(STATUS "AddressSanitizer enabled")
    set(ASAN_FLAGS "-fsanitize=address -fno-omit-frame-pointer -g")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${ASAN_FLAGS}")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${ASAN_FLAGS}")

    # embed runtime ASAN options into binary
    add_compile_definitions(ASAN_OPTIONS="detect_leaks=1:strict_string_checks=1:check_initialization_order=1:detect_stack_use_after_return=1:detect_container_overflow=1:abort_on_error=1")
endif()

# build library without build files and main.cpp
set(LIB_NAME ${PROJECT_NAME}Lib)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX ".*/.*build.*/.*")
list(FILTER SOURCES EXCLUDE REGEX ".*/main\\.cpp$")
list(FILTER SOURCES EXCLUDE REGEX ".*/external/.*")

# editor panels, standalone only
file(GLOB_RECURSE EDITOR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/interface/panels/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/interface/Editor.cpp")
list(REMOVE_ITEM SOURCES ${EDITOR_SOURCES})

# editor interface, not linked by game
file(GLOB_RECURSE INTERFACE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/interface/elements/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/interface/Layer.cpp")
list(REMOVE_ITEM SOURCES ${INTERFACE_SOURCES})

# files -> source with lookup function
function(embed OUTPUT PATTERN HEADER FUNCTION)
    file(GLOB FILES CONFIGURE_DEPENDS ${PATTERN})

    add_custom_command(
        OUTPUT ${OUTPUT}
        COMMAND ${CMAKE_COMMAND}
                -DPATTERN=${PATTERN}
                -DHEADER=${HEADER}
                -DFUNCTION=${FUNCTION}
                -DOUTPUT=${OUTPUT}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/Embed.cmake
        DEPENDS ${FILES} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/Embed.cmake ${CMAKE_CURRENT_SOURCE_DIR}/cmake/Embed.cpp.in
        COMMENT "Embedding ${PATTERN}"
        VERBATIM
    )
endfunction()

set(SHADERS_CPP ${CMAKE_CURRENT_BINARY_DIR}/generated/Shaders.cpp)
set(FONTS_CPP ${CMAKE_CURRENT_BINARY_DIR}/generated/Fonts.cpp)

embed(${SHADERS_CPP} "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/*.glsl" render/Shaders.h BulletRender::render::builtinShader)
embed(${FONTS_CPP} "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/*.ttf" interface/elements/Fonts.h BulletRender::interface::builtinFont)

# render library
add_library(${LIB_NAME} STATIC ${SOURCES} ${SHADERS_CPP})
target_include_directories(${LIB_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# suffix on target only
set_target_properties(${LIB_NAME} PROPERTIES OUTPUT_NAME ${PROJECT_NAME})

# gcc fails on cocoa headers
if(APPLE)
    set(CMAKE_OBJC_COMPILER /usr/bin/clang CACHE FILEPATH "")
    set(CMAKE_OBJCXX_COMPILER /usr/bin/clang++ CACHE FILEPATH "")
    enable_language(OBJC OBJCXX)
endif()

# ImGui library
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui)

# objects, otherwise objcxx picks linker
add_library(imgui_glfw OBJECT ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp)
target_include_directories(imgui_glfw PRIVATE ${IMGUI_DIR})
target_link_libraries(imgui_glfw PRIVATE glfw)

if(APPLE)
    set_source_files_properties(${IMGUI_DIR}/backends/imgui_impl_glfw.cpp PROPERTIES LANGUAGE OBJCXX)
endif()

add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    $<TARGET_OBJECTS:imgui_glfw>
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    ${IMGUI_DIR}/misc/cpp/imgui_stdlib.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/misc/cpp)
target_link_libraries(imgui PUBLIC glfw)

# interface library
set(INTERFACE_NAME ${PROJECT_NAME}InterfaceLib)
add_library(${INTERFACE_NAME} STATIC ${INTERFACE_SOURCES} ${FONTS_CPP})
set_target_properties(${INTERFACE_NAME} PROPERTIES OUTPUT_NAME ${PROJECT_NAME}Interface)
target_link_libraries(${INTERFACE_NAME} PUBLIC ${LIB_NAME} imgui)

# GLAD
add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)
target_link_libraries(${LIB_NAME} PUBLIC glad)

# linking OpenGL
find_package(OpenGL REQUIRED)
target_link_libraries(${LIB_NAME} PUBLIC OpenGL::GL)

# GLFW, wayland through xwayland
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(GLFW_LIBRARY_TYPE STATIC CACHE STRING "" FORCE)
add_subdirectory(external/glfw)

if(APPLE)
    get_target_property(GLFW_SOURCES glfw SOURCES)
    list(FILTER GLFW_SOURCES INCLUDE REGEX "\\.c$")
    list(TRANSFORM GLFW_SOURCES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/external/glfw/src/)
    set_source_files_properties(${GLFW_SOURCES} TARGET_DIRECTORY glfw PROPERTIES LANGUAGE OBJC)
endif()

target_link_libraries(${LIB_NAME} PUBLIC glfw)

# linking glm
find_package(glm REQUIRED)

# no shared glm on user machine
if(TARGET glm::glm-header-only)
    target_link_libraries(${LIB_NAME} PUBLIC glm::glm-header-only)
else()
    target_link_libraries(${LIB_NAME} PUBLIC glm::glm)
endif()

target_compile_definitions(${LIB_NAME} PUBLIC GLM_ENABLE_EXPERIMENTAL)     # gtx

# tinyobjloader library
add_library(tinyobjloader STATIC ${CMAKE_CURRENT_SOURCE_DIR}/external/tinyobjloader/tiny_obj_loader.cc)
target_include_directories(tinyobjloader PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/external/tinyobjloader)
target_link_libraries(${LIB_NAME} PUBLIC tinyobjloader)

# stb_image
add_library(stb_image STATIC ${CMAKE_CURRENT_SOURCE_DIR}/external/stb/stb_image.cpp)
target_include_directories(stb_image PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/external/stb)
target_link_libraries(${LIB_NAME} PUBLIC stb_image)

# stb_truetype
add_library(stb_truetype STATIC ${CMAKE_CURRENT_SOURCE_DIR}/external/stb/stb_truetype.cpp)
target_include_directories(stb_truetype PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/external/stb)
target_link_libraries(${LIB_NAME} PUBLIC stb_truetype)

# if standalone app
if(DEFINED PROJECT_IS_TOP_LEVEL)
    set(_default_app ${PROJECT_IS_TOP_LEVEL})
else()
    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        set(_default_app ON)
    else()
        set(_default_app OFF)
    endif()
endif()

set(BIN_NAME ${PROJECT_NAME})
option(BULLET_RENDER_BUILD_APP "build standalone app with local main.cpp" ${_default_app})

if(BULLET_RENDER_BUILD_APP)
    add_executable(${BIN_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${EDITOR_SOURCES})
    target_link_libraries(${BIN_NAME} PRIVATE ${INTERFACE_NAME})
    set_target_properties(${BIN_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()
