add_library(c89stringutils)
if (NOT TARGET c89stringutils::c89stringutils)
    add_library(c89stringutils::c89stringutils ALIAS c89stringutils)
endif ()

target_sources(c89stringutils
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/c89stringutils_safecrt.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/c89stringutils_string_extras.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/c89stringutils_log.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/c89stringutils_safecrt.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/c89stringutils_string_extras.h"
)

c89stringutils_configure_target(c89stringutils)

target_include_directories(c89stringutils
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
        "$<BUILD_INTERFACE:${PROJECT_BINARY_DIR}>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

include(GenerateExportHeader)
generate_export_header(c89stringutils
    EXPORT_FILE_NAME "${PROJECT_BINARY_DIR}/c89stringutils_export.h"
)

set_target_properties(c89stringutils PROPERTIES
    LINKER_LANGUAGE C
    VERSION "${PROJECT_VERSION}"
    SOVERSION "${PROJECT_VERSION_MAJOR}"
)
set_property(TARGET c89stringutils PROPERTY PUBLIC_HEADER
    "${CMAKE_CURRENT_SOURCE_DIR}/c89stringutils_log.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/c89stringutils_safecrt.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/c89stringutils_string_extras.h"
    "${PROJECT_BINARY_DIR}/c89stringutils_export.h"
    "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.h"
)

################
# Amalgamation #
################

function(_c89stringutils_generate_amalgamation out_file config_file)
    macro(_c89su_read_part out_var rel_file)
        set(_src "${CMAKE_CURRENT_SOURCE_DIR}/${rel_file}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_src}")
        file(READ "${_src}" "${out_var}")
        string(REPLACE "\r\n" "\n" "${out_var}" "${${out_var}}")
    endmacro()

    _c89su_read_part(_export "c89stringutils_export_pregen.h")
    _c89su_read_part(_log "c89stringutils_log.h")
    _c89su_read_part(_safecrt_h "c89stringutils_safecrt.h")
    _c89su_read_part(_extras_h "c89stringutils_string_extras.h")
    _c89su_read_part(_safecrt_c "c89stringutils_safecrt.c")
    _c89su_read_part(_stb "stb_sprintf.h")
    _c89su_read_part(_extras_c "c89stringutils_string_extras.c")

    file(READ "${config_file}" _config)
    string(REPLACE "\r\n" "\n" _config "${_config}")

    string(REPLACE "#include \"stb_sprintf.h\"" "${_stb}" _extras_c "${_extras_c}")

    foreach (_part _export _log _safecrt_h _extras_h _safecrt_c _extras_c)
        string(REGEX REPLACE "#ifdef __cplusplus\n(extern \"C\" [{]|[}])\n#endif /\\* __cplusplus \\*/\n?" "" ${_part} "${${_part}}")
        string(REGEX REPLACE "/\\* clang-format (off|on) \\*/\n?" "" ${_part} "${${_part}}")
        string(REGEX REPLACE "#include (<[^>]+>|\"c89stringutils[^\"]*\")[^\n]*\n?" "" ${_part} "${${_part}}")
    endforeach ()

    file(WRITE "${out_file}"
        "/* c89stringutils Amalgamation STB-style */\n\n"
        "#ifndef C89STRINGUTILS_AMALGAMATION_H\n"
        "#define C89STRINGUTILS_AMALGAMATION_H\n\n"
        "/* clang-format off */\n"
        "#include <stdarg.h>\n"
        "#include <stddef.h>\n"
        "#include <stdio.h>\n"
        "#include <stdlib.h>\n"
        "#include <string.h>\n"
        "#include <errno.h>\n"
        "#include <ctype.h>\n"
        "#include <limits.h>\n\n"
        "${_export}\n\n"
        "${_config}\n\n"
        "#if defined(C89STRINGUTILS_HAVE_WCHAR_H)\n#include <wchar.h>\n#endif\n"
        "#if defined(C89STRINGUTILS_HAVE_SYS_PARAM_H)\n#include <sys/param.h>\n#endif\n"
        "#if defined(C89STRINGUTILS_HAVE_STRINGS_H)\n#include <strings.h>\n#endif\n"
        "/* clang-format on */\n\n"
        "#ifdef __cplusplus\nextern \"C\" {\n#endif /* __cplusplus */\n\n"
        "${_log}\n\n"
        "${_extras_h}\n\n"
        "${_safecrt_h}\n\n"
        "#ifdef C89STRINGUTILS_IMPLEMENTATION\n\n"
        "${_safecrt_c}\n\n"
        "${_extras_c}\n\n"
        "#endif /* C89STRINGUTILS_IMPLEMENTATION */\n\n"
        "#ifdef __cplusplus\n}\n#endif /* __cplusplus */\n\n"
        "#endif /* C89STRINGUTILS_AMALGAMATION_H */\n"
    )
endfunction()

if (C89STRINGUTILS_BUILD_AMALGAMATION)
    _c89stringutils_generate_amalgamation(
        "${PROJECT_BINARY_DIR}/${PROJECT_NAME}_amalgamation.h"
        "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.h"
    )
    set_property(TARGET c89stringutils APPEND PROPERTY PUBLIC_HEADER
        "${PROJECT_BINARY_DIR}/${PROJECT_NAME}_amalgamation.h"
    )

    add_library(c89stringutils_amalgamation INTERFACE)
    if (NOT TARGET c89stringutils::amalgamation)
        add_library(c89stringutils::amalgamation ALIAS c89stringutils_amalgamation)
    endif ()
    target_include_directories(c89stringutils_amalgamation
        INTERFACE
            "$<BUILD_INTERFACE:${PROJECT_BINARY_DIR}>"
            "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    )
endif ()

#################
# Install rules #
#################

function(_c89stringutils_install_package)
    include(CMakePackageConfigHelpers)

    set(_pkg_dir "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}")
    set(_cfg_out "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.cmake")
    set(_ver_out "${PROJECT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake")

    install(TARGETS c89stringutils
        EXPORT c89stringutilsTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        PUBLIC_HEADER DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )
    install(EXPORT c89stringutilsTargets
        NAMESPACE "${PROJECT_NAME}::"
        DESTINATION "${_pkg_dir}"
    )

    configure_package_config_file(
        "${PROJECT_SOURCE_DIR}/cmake/Config.cmake.in"
        "${_cfg_out}"
        INSTALL_DESTINATION "${_pkg_dir}"
        NO_SET_AND_CHECK_MACRO
        NO_CHECK_REQUIRED_COMPONENTS_MACRO
    )
    write_basic_package_version_file(
        "${_ver_out}"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY AnyNewerVersion
    )
    install(FILES "${_cfg_out}" "${_ver_out}"
        DESTINATION "${_pkg_dir}"
    )
endfunction()

if (C89STRINGUTILS_INSTALL)
    _c89stringutils_install_package()
endif ()
