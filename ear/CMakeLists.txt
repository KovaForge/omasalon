# omasalon-ear, the speech helper. It goes into a package of its own and is
# built only with SALON_SHERPA_DIR, an unpacked sherpa-onnx shared release.
find_package(PkgConfig REQUIRED)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3)
find_library(SHERPA_C_API sherpa-onnx-c-api PATHS ${SALON_SHERPA_DIR}/lib NO_DEFAULT_PATH REQUIRED)

add_executable(omasalon-ear main.cpp)
target_include_directories(omasalon-ear PRIVATE ${SALON_SHERPA_DIR}/include)
target_link_libraries(omasalon-ear PRIVATE ${SHERPA_C_API} PkgConfig::PIPEWIRE)
set_target_properties(omasalon-ear PROPERTIES INSTALL_RPATH "$ORIGIN")
# The iPad has 16 KB memory pages.
target_link_options(omasalon-ear PRIVATE -Wl,-z,max-page-size=65536)
