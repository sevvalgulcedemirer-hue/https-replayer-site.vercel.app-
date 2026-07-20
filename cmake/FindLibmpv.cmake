# FindLibmpv.cmake
#
# Locates libmpv (client API).
#
# Hints:
#   MPV_ROOT        - root of an extracted libmpv dev package
#                     (expects include/mpv/client.h and the import/shared lib)
#
# Defines:
#   Libmpv::Libmpv        - imported target
#   LIBMPV_RUNTIME_DLL    - path to libmpv-2.dll on Windows (if found)

include(FindPackageHandleStandardArgs)

# pkg-config covers Homebrew (macOS), MSYS2 and every Linux distro.
find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(PC_MPV QUIET mpv)
endif()

find_path(LIBMPV_INCLUDE_DIR
    NAMES mpv/client.h
    HINTS
        ${PC_MPV_INCLUDE_DIRS}
        $ENV{MPV_ROOT}/include
        ${MPV_ROOT}/include
    PATHS
        /opt/homebrew/include
        /usr/local/include
)

find_library(LIBMPV_LIBRARY
    NAMES mpv libmpv libmpv-2 libmpv.dll
    HINTS
        ${PC_MPV_LIBRARY_DIRS}
        $ENV{MPV_ROOT}
        $ENV{MPV_ROOT}/lib
        ${MPV_ROOT}
        ${MPV_ROOT}/lib
    PATHS
        /opt/homebrew/lib
        /usr/local/lib
)

if(WIN32)
    find_file(LIBMPV_RUNTIME_DLL
        NAMES libmpv-2.dll mpv-2.dll
        HINTS
            $ENV{MPV_ROOT}
            $ENV{MPV_ROOT}/bin
            ${MPV_ROOT}
            ${MPV_ROOT}/bin
    )
endif()

find_package_handle_standard_args(Libmpv
    REQUIRED_VARS LIBMPV_LIBRARY LIBMPV_INCLUDE_DIR
)

if(Libmpv_FOUND AND NOT TARGET Libmpv::Libmpv)
    add_library(Libmpv::Libmpv UNKNOWN IMPORTED)
    set_target_properties(Libmpv::Libmpv PROPERTIES
        IMPORTED_LOCATION "${LIBMPV_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${LIBMPV_INCLUDE_DIR}"
    )
endif()

mark_as_advanced(LIBMPV_INCLUDE_DIR LIBMPV_LIBRARY LIBMPV_RUNTIME_DLL)
