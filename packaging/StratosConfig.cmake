# StratosConfig.cmake — Relocatable CMake package config for STRATOS (C11 ABI v1.2)
#
# Provides:
#   Stratos::stratos     (IMPORTED SHARED library target)
#   STRATOS_INCLUDE_DIRS
#   STRATOS_LIBRARIES
#   STRATOS_EXECUTABLE   (optional CLI binary if bundled alongside the library)
#
# Supports BOTH standard Unix prefix layouts (include/, lib/, bin/) and flat
# extracted GitHub Release bundles (stratos.h + libstratos.so/.dylib/stratos.dll).

get_filename_component(_STRATOS_CMAKE_DIR "${CMAKE_CURRENT_LIST_FILE}" PATH)
get_filename_component(_STRATOS_PREFIX_1 "${_STRATOS_CMAKE_DIR}/.." ABSOLUTE)
get_filename_component(_STRATOS_PREFIX_3 "${_STRATOS_CMAKE_DIR}/../../.." ABSOLUTE)

find_path(STRATOS_INCLUDE_DIR
    NAMES stratos.h stratos_blood.h
    HINTS
        "${_STRATOS_CMAKE_DIR}"
        "${_STRATOS_CMAKE_DIR}/include"
        "${_STRATOS_PREFIX_1}"
        "${_STRATOS_PREFIX_1}/include"
        "${_STRATOS_PREFIX_3}/include"
    NO_DEFAULT_PATH
)

if(WIN32)
    find_library(STRATOS_IMPLIB
        NAMES stratos stratos_blood
        HINTS
            "${_STRATOS_CMAKE_DIR}"
            "${_STRATOS_CMAKE_DIR}/lib"
            "${_STRATOS_PREFIX_1}"
            "${_STRATOS_PREFIX_1}/lib"
            "${_STRATOS_PREFIX_1}/build"
            "${_STRATOS_PREFIX_3}/lib"
        NO_DEFAULT_PATH
    )
    find_file(STRATOS_DLL
        NAMES stratos.dll stratos_blood.dll
        HINTS
            "${_STRATOS_CMAKE_DIR}"
            "${_STRATOS_CMAKE_DIR}/bin"
            "${_STRATOS_PREFIX_1}"
            "${_STRATOS_PREFIX_1}/bin"
            "${_STRATOS_PREFIX_1}/build"
            "${_STRATOS_PREFIX_3}/bin"
        NO_DEFAULT_PATH
    )
    set(STRATOS_LIBRARY "${STRATOS_IMPLIB}")
else()
    find_library(STRATOS_LIBRARY
        NAMES stratos stratos_blood
        HINTS
            "${_STRATOS_CMAKE_DIR}"
            "${_STRATOS_CMAKE_DIR}/lib"
            "${_STRATOS_PREFIX_1}"
            "${_STRATOS_PREFIX_1}/lib"
            "${_STRATOS_PREFIX_1}/build"
            "${_STRATOS_PREFIX_3}/lib"
        NO_DEFAULT_PATH
    )
endif()

find_program(STRATOS_EXECUTABLE
    NAMES stratos stratos.exe
    HINTS
        "${_STRATOS_CMAKE_DIR}"
        "${_STRATOS_CMAKE_DIR}/bin"
        "${_STRATOS_PREFIX_1}"
        "${_STRATOS_PREFIX_1}/bin"
        "${_STRATOS_PREFIX_1}/build"
        "${_STRATOS_PREFIX_3}/bin"
    NO_DEFAULT_PATH
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Stratos
    REQUIRED_VARS STRATOS_INCLUDE_DIR STRATOS_LIBRARY
)

if(Stratos_FOUND AND NOT TARGET Stratos::stratos)
    add_library(Stratos::stratos SHARED IMPORTED)
    set_target_properties(Stratos::stratos PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${STRATOS_INCLUDE_DIR}"
    )
    if(WIN32)
        set_target_properties(Stratos::stratos PROPERTIES
            IMPORTED_IMPLIB "${STRATOS_IMPLIB}"
        )
        if(STRATOS_DLL)
            set_target_properties(Stratos::stratos PROPERTIES
                IMPORTED_LOCATION "${STRATOS_DLL}"
            )
        endif()
    else()
        set_target_properties(Stratos::stratos PROPERTIES
            IMPORTED_LOCATION "${STRATOS_LIBRARY}"
        )
    endif()
endif()

set(STRATOS_INCLUDE_DIRS "${STRATOS_INCLUDE_DIR}")
set(STRATOS_LIBRARIES "${STRATOS_LIBRARY}")

unset(_STRATOS_CMAKE_DIR)
unset(_STRATOS_PREFIX_1)
unset(_STRATOS_PREFIX_3)
