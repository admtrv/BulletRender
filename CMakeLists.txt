# CMakeLists.txt

cmake_minimum_required(VERSION 3.22)
project(BulletRender)

set(CMAKE_CXX_STANDARD 20)

# no optimization otherwise
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

include(cmake/Sanitize.cmake)
include(cmake/Embed.cmake)

# bundled libraries
add_subdirectory(external)

# system libraries
find_package(OpenGL REQUIRED)
find_package(glm REQUIRED)

# no shared glm on user machine
if(TARGET glm::glm-header-only)
    set(GLM_TARGET glm::glm-header-only)
else()
    set(GLM_TARGET glm::glm)
endif()

# sources
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

# editor panels, standalone only
file(GLOB_RECURSE EDITOR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/interface/panels/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/interface/Editor.cpp")

# editor interface, not linked by game
file(GLOB_RECURSE INTERFACE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/interface/elements/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/interface/Layer.cpp")

list(REMOVE_ITEM SOURCES ${EDITOR_SOURCES} ${INTERFACE_SOURCES})

# embedded assets
set(SHADERS_CPP ${CMAKE_CURRENT_BINARY_DIR}/generated/Shaders.cpp)
set(FONTS_CPP ${CMAKE_CURRENT_BINARY_DIR}/generated/Fonts.cpp)

embed(${SHADERS_CPP} "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/*.glsl" render/Shaders.h BulletRender::render::builtinShader)
embed(${FONTS_CPP} "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/*.ttf" interface/elements/Fonts.h BulletRender::interface::builtinFont)

# render library
set(LIB_NAME ${PROJECT_NAME}Lib)
add_library(${LIB_NAME} STATIC ${SOURCES} ${SHADERS_CPP})
target_include_directories(${LIB_NAME} PUBLIC src)
target_compile_definitions(${LIB_NAME} PUBLIC GLM_ENABLE_EXPERIMENTAL)     # gtx
target_link_libraries(${LIB_NAME}
    PUBLIC glad glfw OpenGL::GL ${GLM_TARGET}
    PRIVATE stb tinyobjloader
)

# suffix on target only
set_target_properties(${LIB_NAME} PROPERTIES OUTPUT_NAME ${PROJECT_NAME})

# interface library
set(INTERFACE_NAME ${PROJECT_NAME}InterfaceLib)
add_library(${INTERFACE_NAME} STATIC ${INTERFACE_SOURCES} ${FONTS_CPP})
target_link_libraries(${INTERFACE_NAME} PUBLIC ${LIB_NAME} imgui)
set_target_properties(${INTERFACE_NAME} PROPERTIES OUTPUT_NAME ${PROJECT_NAME}Interface)

# standalone app
option(BULLET_RENDER_BUILD_APP "build standalone app with local main.cpp" ${PROJECT_IS_TOP_LEVEL})

if(BULLET_RENDER_BUILD_APP)
    add_executable(${PROJECT_NAME} main.cpp ${EDITOR_SOURCES})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${INTERFACE_NAME})
    set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()
