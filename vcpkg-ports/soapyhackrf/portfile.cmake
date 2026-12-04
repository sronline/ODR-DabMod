# Overlay port: SoapyHackRF (SoapySDR module for the HackRF)
# Note: Created with AI assistance (Claude) - review before production use.

vcpkg_from_git(
    OUT_SOURCE_PATH SOURCE_PATH
    URL https://github.com/pothosware/SoapyHackRF
    REF 0b8d3f691ed53eae8e9837804a5dcecd313bd15a  # tag soapy-hackrf-0.3.6
    HEAD_REF master
)

vcpkg_find_acquire_program(PKGCONFIG)

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        "-DPKG_CONFIG_EXECUTABLE=${PKGCONFIG}"
)

vcpkg_cmake_install()

# The module is a plugin DLL that SoapySDR loads at runtime from
# lib/SoapySDR/modules<ABI>/. It has no headers, no import library and
# lives in lib/ by design.
set(VCPKG_POLICY_ALLOW_DLLS_IN_LIB enabled)
set(VCPKG_POLICY_DLLS_WITHOUT_LIBS enabled)
set(VCPKG_POLICY_DLLS_WITHOUT_EXPORTS enabled)
set(VCPKG_POLICY_EMPTY_INCLUDE_FOLDER enabled)

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
