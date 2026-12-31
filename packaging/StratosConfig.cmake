# StratosConfig.cmake — Relocatable CMake package config for STRATOS (C11 ABI v1.3)
#
# Provides:
#   Stratos::stratos      (IMPORTED SHARED library target — Full tier, if present)
#   Stratos::core         (IMPORTED SHARED library target — Lean Core tier, if present)
#   STRATOS_INCLUDE_DIRS
#   STRATOS_LIBRARIES
#   STRATOS_CORE_LIBRARIES
#   STRATOS_EXECUTABLE      (optional stratos CLI binary)
#   STRATOS_CORE_EXECUTABLE (optional stratos-core CLI binary)
#
# Supports BOTH standard Unix prefix layouts (include/, lib/, bin/) and flat
# extracted GitHub Release bundles (stratos.h / stratos_core.h + shared libraries).

get_filename_component(_STRATOS_CMAKE_DIR "${CMAKE_CURRENT_LIST_FILE}" PATH)
get_filename_component(_STRATOS_PREFIX_1 "${_STRATOS_CMAKE_DIR}/.." ABSOLUTE)
get_filename_component(_STRATOS_PREFIX_2 "${_STRATOS_CMAKE_DIR}/../.." ABSOLUTE)
get_filename_component(_STRATOS_PREFIX_3 "${_STRATOS_CMAKE_DIR}/../../.." ABSOLUTE)
get_filename_component(_STRATOS_PREFIX_4 "${_STRATOS_CMAKE_DIR}/../../../.." ABSOLUTE)

find_path(STRATOS_INCLUDE_DIR
    NAMES stratos.h stratos_core.h stratos_blood.h
    HINTS
        "${_STRATOS_CMAKE_DIR}"
        "${_STRATOS_CMAKE_DIR}/include"
        "${_STRATOS_PREFIX_1}"
        "${_STRATOS_PREFIX_1}/include"
        "${_STRATOS_PREFIX_3}/include"
        "${_STRATOS_PREFIX_4}/include"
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

    find_library(STRATOS_CORE_IMPLIB
        NAMES stratos_core
        HINTS
            "${_STRATOS_CMAKE_DIR}"
            "${_STRATOS_CMAKE_DIR}/lib"
            "${_STRATOS_PREFIX_1}"
            "${_STRATOS_PREFIX_1}/lib"
            "${_STRATOS_PREFIX_1}/build"
            "${_STRATOS_PREFIX_3}/lib"
        NO_DEFAULT_PATH
    )
    find_file(STRATOS_CORE_DLL
        NAMES stratos_core.dll
        HINTS
            "${_STRATOS_CMAKE_DIR}"
            "${_STRATOS_CMAKE_DIR}/bin"
            "${_STRATOS_PREFIX_1}"
            "${_STRATOS_PREFIX_1}/bin"
            "${_STRATOS_PREFIX_1}/build"
            "${_STRATOS_PREFIX_3}/bin"
        NO_DEFAULT_PATH
    )
    set(STRATOS_CORE_LIBRARY "${STRATOS_CORE_IMPLIB}")
else()
    find_library(STRATOS_LIBRARY
        NAMES stratos stratos_blood
        HINTS
            "${_STRATOS_CMAKE_DIR}"
            "${_STRATOS_CMAKE_DIR}/lib"
            "${_STRATOS_PREFIX_1}"
            "${_STRATOS_PREFIX_1}/lib"
            "${_STRATOS_PREFIX_1}/build"
            "${_STRATOS_PREFIX_2}"
            "${_STRATOS_PREFIX_3}/lib"
            "${_STRATOS_PREFIX_4}/lib"
        NO_DEFAULT_PATH
    )
    find_library(STRATOS_CORE_LIBRARY
        NAMES stratos_core
        HINTS
            "${_STRATOS_CMAKE_DIR}"
            "${_STRATOS_CMAKE_DIR}/lib"
            "${_STRATOS_PREFIX_1}"
            "${_STRATOS_PREFIX_1}/lib"
            "${_STRATOS_PREFIX_1}/build"
            "${_STRATOS_PREFIX_2}"
            "${_STRATOS_PREFIX_3}/lib"
            "${_STRATOS_PREFIX_4}/lib"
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
        "${_STRATOS_PREFIX_4}/bin"
    NO_DEFAULT_PATH
)

find_program(STRATOS_CORE_EXECUTABLE
    NAMES stratos-core stratos-core.exe
    HINTS
        "${_STRATOS_CMAKE_DIR}"
        "${_STRATOS_CMAKE_DIR}/bin"
        "${_STRATOS_PREFIX_1}"
        "${_STRATOS_PREFIX_1}/bin"
        "${_STRATOS_PREFIX_1}/build"
        "${_STRATOS_PREFIX_3}/bin"
        "${_STRATOS_PREFIX_4}/bin"
    NO_DEFAULT_PATH
)

if(STRATOS_LIBRARY)
    set(_STRATOS_FOUND_LIB "${STRATOS_LIBRARY}")
elseif(STRATOS_CORE_LIBRARY)
    set(_STRATOS_FOUND_LIB "${STRATOS_CORE_LIBRARY}")
endif()

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Stratos
    REQUIRED_VARS STRATOS_INCLUDE_DIR _STRATOS_FOUND_LIB
)

if(Stratos_FOUND AND STRATOS_LIBRARY AND NOT TARGET Stratos::stratos)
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

if(Stratos_FOUND AND STRATOS_CORE_LIBRARY AND NOT TARGET Stratos::core)
    add_library(Stratos::core SHARED IMPORTED)
    set_target_properties(Stratos::core PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${STRATOS_INCLUDE_DIR}"
    )
    if(WIN32)
        set_target_properties(Stratos::core PROPERTIES
            IMPORTED_IMPLIB "${STRATOS_CORE_IMPLIB}"
        )
        if(STRATOS_CORE_DLL)
            set_target_properties(Stratos::core PROPERTIES
                IMPORTED_LOCATION "${STRATOS_CORE_DLL}"
            )
        endif()
    else()
        set_target_properties(Stratos::core PROPERTIES
            IMPORTED_LOCATION "${STRATOS_CORE_LIBRARY}"
        )
    endif()
endif()

set(STRATOS_INCLUDE_DIRS "${STRATOS_INCLUDE_DIR}")
set(STRATOS_LIBRARIES "${STRATOS_LIBRARY}")
set(STRATOS_CORE_LIBRARIES "${STRATOS_CORE_LIBRARY}")

unset(_STRATOS_FOUND_LIB)
unset(_STRATOS_CMAKE_DIR)
unset(_STRATOS_PREFIX_1)
unset(_STRATOS_PREFIX_2)
unset(_STRATOS_PREFIX_3)
unset(_STRATOS_PREFIX_4)
