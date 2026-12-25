# Sanitize.cmake

include_guard(GLOBAL)     # engine and render both include

option(SANITIZE "enable AddressSanitizer" OFF)

if(SANITIZE)
    message(STATUS "AddressSanitizer enabled")

    # c and c++ only, objc has clang runtime
    add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:-fsanitize=address;-fno-omit-frame-pointer;-g>")
    add_link_options(-fsanitize=address)
endif()
