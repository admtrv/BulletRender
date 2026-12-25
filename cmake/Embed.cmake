# Embed.cmake

# files -> source with lookup function
function(embed OUTPUT PATTERN HEADER FUNCTION)
    file(GLOB FILES CONFIGURE_DEPENDS ${PATTERN})

    set(SCRIPT ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/EmbedScript.cmake)
    set(TEMPLATE ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Embed.cpp.in)

    add_custom_command(
        OUTPUT ${OUTPUT}
        COMMAND ${CMAKE_COMMAND}
                -DPATTERN=${PATTERN}
                -DHEADER=${HEADER}
                -DFUNCTION=${FUNCTION}
                -DOUTPUT=${OUTPUT}
                -P ${SCRIPT}
        DEPENDS ${FILES} ${SCRIPT} ${TEMPLATE}
        COMMENT "Embedding ${PATTERN}"
        VERBATIM
    )
endfunction()
