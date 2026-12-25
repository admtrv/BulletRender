# EmbedScript.cmake

# files -> byte arrays, found by name

file(GLOB FILES ${PATTERN})
list(SORT FILES)

set(ARRAYS "")
set(ENTRIES "")

foreach(FILE ${FILES})
    get_filename_component(NAME ${FILE} NAME)
    string(MAKE_C_IDENTIFIER ${NAME} SYMBOL)

    file(READ ${FILE} BYTES HEX)
    string(REGEX REPLACE "(..)" "0x\\1," BYTES "${BYTES}")

    string(APPEND ARRAYS "static const unsigned char ${SYMBOL}[] = {${BYTES}};\n")
    string(APPEND ENTRIES "    {\"${NAME}\", {reinterpret_cast<const char*>(${SYMBOL}), sizeof(${SYMBOL})}},\n")
endforeach()

configure_file(${CMAKE_CURRENT_LIST_DIR}/Embed.cpp.in ${OUTPUT} @ONLY)
