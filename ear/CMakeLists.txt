# omasalon-ear, the speech helper. It goes into a package of its own and is
# built only with SALON_SHERPA_DIR, an unpacked sherpa-onnx shared release.
# The package builds this folder on its own: it needs neither Qt nor the game.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  cmake_minimum_required(VERSION 3.25)
  project(omasalon-ear LANGUAGES CXX)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()
find_package(PkgConfig REQUIRED)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3)
find_library(SHERPA_C_API sherpa-onnx-c-api PATHS ${SALON_SHERPA_DIR}/lib NO_DEFAULT_PATH REQUIRED)

add_executable(omasalon-ear main.cpp)
target_include_directories(omasalon-ear PRIVATE ${SALON_SHERPA_DIR}/include)
target_link_libraries(omasalon-ear PRIVATE ${SHERPA_C_API} PkgConfig::PIPEWIRE)
set_target_properties(omasalon-ear PROPERTIES INSTALL_RPATH "$ORIGIN")
# The iPad has 16 KB memory pages.
target_link_options(omasalon-ear PRIVATE -Wl,-z,max-page-size=65536)

# Its tests need the model, SALON_EAR_MODEL (the unpacked kroko model with silero_vad.onnx beside it), and the
# two spoken sentences, SALON_EAR_CLIPS (see test_ear.py).
set(SALON_EAR_MODEL "" CACHE PATH "Model folder, to test omasalon-ear")
set(SALON_EAR_CLIPS "" CACHE PATH "Folder with the spoken sentences of test_ear.py")
if(SALON_EAR_MODEL AND SALON_EAR_CLIPS)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_test(NAME ear COMMAND Python3::Interpreter -B ${CMAKE_CURRENT_SOURCE_DIR}/test_ear.py)
  set_tests_properties(ear PROPERTIES ENVIRONMENT "EAR=$<TARGET_FILE:omasalon-ear>;EAR_MODEL=${SALON_EAR_MODEL};EAR_CLIPS=${SALON_EAR_CLIPS}")
endif()
