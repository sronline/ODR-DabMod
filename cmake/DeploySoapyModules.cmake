# Copies the SoapySDR modules installed by vcpkg, and the DLLs they need,
# next to odr-dabmod.exe. vcpkg's automatic DLL deployment only covers the
# DLLs the executable links to directly, not those of plugin modules.
#
# Called as a post-build step (see CMakeLists.txt) with:
#   -DINSTALLED_DIR=<vcpkg_installed>/<triplet>[/debug]
#   -DDEST_DIR=<directory of odr-dabmod.exe>
#
# Note: Created with AI assistance (Claude) - review before production use.
#
# This file is part of ODR-DabMod, licensed under the GNU General Public
# License version 3 or later. See COPYING for details.

if(NOT INSTALLED_DIR OR NOT DEST_DIR)
    message(FATAL_ERROR "INSTALLED_DIR and DEST_DIR must be set")
endif()

# Modules: <installed>/lib/SoapySDR/modules<ABI>/*.dll
#       -> <exe dir>/SoapySDR/modules<ABI>/
file(GLOB module_dirs LIST_DIRECTORIES true "${INSTALLED_DIR}/lib/SoapySDR/modules*")
foreach(module_dir IN LISTS module_dirs)
    if(IS_DIRECTORY "${module_dir}")
        get_filename_component(abi_dir_name "${module_dir}" NAME)
        file(GLOB modules "${module_dir}/*.dll")
        if(modules)
            file(COPY ${modules} DESTINATION "${DEST_DIR}/SoapySDR/${abi_dir_name}")
            message(STATUS "Deployed SoapySDR modules to ${DEST_DIR}/SoapySDR/${abi_dir_name}")
        endif()
    endif()
endforeach()

# Runtime dependencies of the modules
file(GLOB module_deps
    "${INSTALLED_DIR}/bin/*hackrf*.dll"
    "${INSTALLED_DIR}/bin/libusb*.dll"
    "${INSTALLED_DIR}/bin/pthread*.dll")
if(module_deps)
    file(COPY ${module_deps} DESTINATION "${DEST_DIR}")
endif()
