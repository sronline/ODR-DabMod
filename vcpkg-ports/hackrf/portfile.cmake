# Overlay port: libhackrf (host library only, no hackrf-tools)
# Note: Created with AI assistance (Claude) - review before production use.

vcpkg_from_git(
    OUT_SOURCE_PATH SOURCE_PATH
    URL https://github.com/greatscottgadgets/hackrf
    REF 1cfe7dfe98d333450217d50e3f3a1ad0702e000f  # tag v2026.01.3
    HEAD_REF master
)

vcpkg_find_acquire_program(PKGCONFIG)

# On Windows, libhackrf installs the runtime dependencies from
# <build>/src/<config>/ (only present with multi-config generators).
# Create these folders so the install step also works with Ninja.
file(MAKE_DIRECTORY
    "${CURRENT_BUILDTREES_DIR}/${TARGET_TRIPLET}-rel/src/Release"
    "${CURRENT_BUILDTREES_DIR}/${TARGET_TRIPLET}-dbg/src/Debug")

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}/host/libhackrf"
    OPTIONS
        -DENABLE_SHARED_LIB=ON
        -DENABLE_STATIC_LIB=OFF
        -DINSTALL_UDEV_RULES=OFF
        "-DPKG_CONFIG_EXECUTABLE=${PKGCONFIG}"
)

vcpkg_cmake_install()

if(VCPKG_TARGET_IS_WINDOWS)
    foreach(prefix IN ITEMS "${CURRENT_PACKAGES_DIR}" "${CURRENT_PACKAGES_DIR}/debug")
        # libhackrf installs everything into bin/ on Windows: move the import
        # libraries to lib/ where vcpkg and the linker expect them
        file(GLOB import_libs "${prefix}/bin/*.lib" "${prefix}/bin/*.dll.a")
        if(import_libs)
            file(MAKE_DIRECTORY "${prefix}/lib")
            foreach(import_lib IN LISTS import_libs)
                get_filename_component(name "${import_lib}" NAME)
                file(RENAME "${import_lib}" "${prefix}/lib/${name}")
            endforeach()
        endif()
        # copies of libusb/pthreads DLLs belong to their own ports
        file(GLOB foreign_dlls "${prefix}/bin/libusb*.dll" "${prefix}/bin/pthread*.dll")
        if(foreign_dlls)
            file(REMOVE ${foreign_dlls})
        endif()
    endforeach()
endif()

# The exported CMake config refers to the original (Windows: bin/) library
# locations; consumers use pkg-config / find_library instead.
file(REMOVE_RECURSE
    "${CURRENT_PACKAGES_DIR}/lib/cmake"
    "${CURRENT_PACKAGES_DIR}/debug/lib/cmake"
    "${CURRENT_PACKAGES_DIR}/debug/include")

vcpkg_fixup_pkgconfig()

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/COPYING")
