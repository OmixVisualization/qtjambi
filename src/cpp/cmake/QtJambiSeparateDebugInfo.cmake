# Separate debug information of an ELF library or executable (cmake -P, called as POST_BUILD command by
# qtjambi_apply_force_debug_info in QtJambiBuild.cmake), like qmake's separate_debug_info:
#   objcopy --only-keep-debug <file> <file>.debug
#   objcopy <strip mode> <file>
#   objcopy --add-gnu-debuglink=<debuglink> <file>
#
# Only once per link: CMake's Ninja generator runs the POST_BUILD commands of a versioned shared library with the
# creation of its symlinks (CMAKE_SYMLINK_LIBRARY). As objcopy changes the library after the symlinks were created,
# that step is out of date in every following build and runs again without a new link. Run on an already
# stripped library, --only-keep-debug would replace <file>.debug by a file without debug information (and
# --add-gnu-debuglink fails with "debuglink section already exists"). So a file that already has a
# .gnu_debuglink section is left as it is.
#
# Variables: OBJCOPY, READELF (may be empty: then no check), FILE, STRIP_MODE (--strip-debug or
# --strip-unneeded), DEBUGLINK (argument of --add-gnu-debuglink, default <FILE>.debug)

if(NOT OBJCOPY OR NOT FILE OR NOT STRIP_MODE)
    message(FATAL_ERROR "QtJambiSeparateDebugInfo.cmake: OBJCOPY, FILE and STRIP_MODE are required")
endif()
if(NOT DEBUGLINK)
    set(DEBUGLINK "${FILE}.debug")
endif()

if(READELF)
    execute_process(COMMAND "${READELF}" -S --wide "${FILE}"
                    OUTPUT_VARIABLE sections ERROR_QUIET RESULT_VARIABLE result)
    if(result EQUAL 0 AND sections MATCHES "\\.gnu_debuglink")
        # already separated: no new link since the last run
        return()
    endif()
endif()

execute_process(COMMAND "${OBJCOPY}" --only-keep-debug "${FILE}" "${FILE}.debug" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${OBJCOPY}" ${STRIP_MODE} "${FILE}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${OBJCOPY}" "--add-gnu-debuglink=${DEBUGLINK}" "${FILE}" COMMAND_ERROR_IS_FATAL ANY)
