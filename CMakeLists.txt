cmake_minimum_required(VERSION 3.25)
project(omasalon VERSION 0.3.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# The name sits here and nowhere else in the build.
set(APP_ID io.github.kovaforge.omasalon)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick Quick3D ShaderTools Svg Network)
qt_standard_project_setup(REQUIRES 6.8)
find_package(ZXing 3 REQUIRED) # the QR code that holds the voice's key

# The game core is Blood. SALON_CORE_DIR takes one that is already built (libsalon.a and salon.h):
# tools/package does that for the iPad, because the build container has no Blood.
set(SALON_CORE_DIR "" CACHE PATH "Folder with a built libsalon.a and salon.h")
if(NOT SALON_CORE_DIR)
  set(SALON_CORE_DIR ${CMAKE_BINARY_DIR}/core)
  file(MAKE_DIRECTORY ${SALON_CORE_DIR})
  add_custom_command(
    OUTPUT ${SALON_CORE_DIR}/libsalon.a ${SALON_CORE_DIR}/salon.h
    COMMAND ${CMAKE_SOURCE_DIR}/tools/build-core ${SALON_CORE_DIR}
    DEPENDS core/salon.blood core/api.blood core/package.blood tools/build-core
    VERBATIM)
  add_custom_target(salon_core DEPENDS ${SALON_CORE_DIR}/libsalon.a ${SALON_CORE_DIR}/salon.h)
endif()
add_library(salon STATIC IMPORTED)
set_target_properties(salon PROPERTIES IMPORTED_LOCATION ${SALON_CORE_DIR}/libsalon.a)
target_include_directories(salon INTERFACE ${SALON_CORE_DIR})
target_link_libraries(salon INTERFACE m)

add_library(engine STATIC app/core.cpp app/core.h)
target_include_directories(engine PUBLIC app)
target_link_libraries(engine PUBLIC salon)
if(TARGET salon_core)
  add_dependencies(engine salon_core)
endif()

# Sound goes out through PipeWire, which every Omarchy computer runs.
find_package(PkgConfig REQUIRED)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3)
add_library(sound STATIC app/mixer.cpp app/mixer.h)
target_include_directories(sound PUBLIC app)

qt_add_executable(omasalon app/main.cpp)
qt_add_qml_module(omasalon
  URI OmaSalon
  QML_FILES app/Main.qml app/Scene.qml app/Station.qml app/Bubble.qml app/Grownups.qml app/TalkButton.qml
  RESOURCES app/hair.vert app/hair.frag
  SOURCES app/chair.cpp app/chair.h app/touchlog.h app/writer.h app/hair.cpp app/hair.h app/shape.cpp app/shape.h app/sounds.cpp app/sounds.h app/door.h app/wisher.cpp app/wisher.h app/voice.cpp app/voice.h app/speaker.cpp app/speaker.h
      app/talk.cpp app/talk.h app/scanner.cpp app/scanner.h app/qr.cpp app/qr.h app/ear.cpp app/ear.h app/heard.cpp app/heard.h)
target_include_directories(omasalon PRIVATE app)
target_compile_definitions(omasalon PRIVATE
  APP_ID="${APP_ID}" APP_VERSION="${PROJECT_VERSION}"
  DATA_DIR="${CMAKE_INSTALL_PREFIX}/share/omasalon"
  EAR_PATH="${CMAKE_INSTALL_PREFIX}/lib/omasalon/omasalon-ear")
target_link_libraries(omasalon PRIVATE engine sound PkgConfig::PIPEWIRE ZXing::ZXing Qt6::Quick Qt6::Quick3D Qt6::Svg Qt6::Network)
# The iPad has 16 KB memory pages.
target_link_options(omasalon PRIVATE -Wl,-z,max-page-size=65536)

include(GNUInstallDirs)
install(TARGETS omasalon RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY data/looks data/models data/sounds data/visitors DESTINATION ${CMAKE_INSTALL_DATADIR}/omasalon)
install(FILES data/voices.json data/words.txt data/words.LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/omasalon)
install(FILES packaging/${APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/${APP_ID}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

include(CTest)
if(BUILD_TESTING)
  # An emulated build (aarch64 on a PC) runs the same tests many times slower. Only the time they may take grows;
  # what they check stays the same.
  set(SALON_TEST_SLOW 1 CACHE STRING "How many times longer the tests may take")
  math(EXPR touch_time "400 * ${SALON_TEST_SLOW}")
  math(EXPR tiles_time "600 * ${SALON_TEST_SLOW}")
  math(EXPR voice_time "120 * ${SALON_TEST_SLOW}")
  math(EXPR function_time "300000 * ${SALON_TEST_SLOW}") # Qt Test's own limit for one test
  add_executable(core_test tests/core_test.cpp)
  target_link_libraries(core_test PRIVATE engine)
  add_test(NAME core COMMAND core_test)
  find_package(Qt6 6.8 REQUIRED COMPONENTS Test)
  qt_add_executable(touch_test tests/touch_test.cpp app/chair.cpp app/chair.h app/touchlog.h)
  target_compile_definitions(touch_test PRIVATE VISITOR="${CMAKE_SOURCE_DIR}/data/visitors/juno")
  target_link_libraries(touch_test PRIVATE engine Qt6::Quick Qt6::Quick3D Qt6::Test)
  add_test(NAME touch COMMAND touch_test)
  set_tests_properties(touch PROPERTIES TIMEOUT ${touch_time}
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QTEST_FUNCTION_TIMEOUT=${function_time}")
  # The same window as the program's, with its tiles.
  qt_add_executable(window_test tests/window_test.cpp)
  qt_add_qml_module(window_test
    URI OmaSalon
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/window_test_qml/OmaSalon
    QML_FILES app/Main.qml app/Scene.qml app/Station.qml app/Bubble.qml app/Grownups.qml app/TalkButton.qml
    SOURCES app/chair.cpp app/chair.h app/touchlog.h app/writer.h app/hair.cpp app/hair.h app/shape.cpp app/shape.h app/sounds.cpp app/sounds.h app/door.h app/wisher.cpp app/wisher.h app/voice.cpp app/voice.h app/speaker.cpp app/speaker.h
      app/talk.cpp app/talk.h app/scanner.cpp app/scanner.h app/qr.cpp app/qr.h app/ear.cpp app/ear.h app/heard.cpp app/heard.h
    RESOURCES app/hair.vert app/hair.frag)
  target_include_directories(window_test PRIVATE app)
  target_compile_definitions(window_test PRIVATE DATA="${CMAKE_SOURCE_DIR}/data")
  target_link_libraries(window_test PRIVATE engine sound PkgConfig::PIPEWIRE ZXing::ZXing Qt6::Quick Qt6::Quick3D Qt6::Svg Qt6::Network Qt6::Test)
  add_test(NAME tiles COMMAND window_test)
  set_tests_properties(tiles PROPERTIES TIMEOUT ${tiles_time}
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QTEST_FUNCTION_TIMEOUT=${function_time}")
  qt_add_executable(voice_test tests/voice_test.cpp app/speaker.cpp app/speaker.h app/talk.cpp app/talk.h app/qr.cpp app/qr.h app/heard.cpp app/heard.h)
  target_include_directories(voice_test PRIVATE app)
  target_compile_definitions(voice_test PRIVATE DATA="${CMAKE_SOURCE_DIR}/data")
  target_link_libraries(voice_test PRIVATE ZXing::ZXing Qt6::Gui Qt6::Network Qt6::Test)
  add_test(NAME voice COMMAND voice_test)
  set_tests_properties(voice PROPERTIES TIMEOUT ${voice_time}
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QTEST_FUNCTION_TIMEOUT=${function_time}")
  add_executable(sound_test tests/sound_test.cpp)
  target_link_libraries(sound_test PRIVATE sound)
  add_test(NAME sound COMMAND sound_test ${CMAKE_SOURCE_DIR}/data/sounds)
  # The whole program, playing by itself. Qt Quick 3D draws nothing without a graphics interface, so these two
  # need a virtual X screen: without xvfb-run they are not there.
  find_program(XVFB_RUN xvfb-run)
  if(XVFB_RUN)
    foreach(shape landscape portrait)
      add_test(NAME window_${shape}
        COMMAND ${XVFB_RUN} -a -s "-screen 0 1600x1200x24" $<TARGET_FILE:omasalon>
          --data ${CMAKE_SOURCE_DIR}/data --demo 2 --shape ${shape} --shot ${CMAKE_BINARY_DIR}/${shape}.png)
      set_tests_properties(window_${shape} PROPERTIES TIMEOUT 120 RESOURCE_LOCK xvfb # two that start together can take the same screen
        ENVIRONMENT "QT_QPA_PLATFORM=xcb;WAYLAND_DISPLAY=;DBUS_SESSION_BUS_ADDRESS=disabled:")
    endforeach()
    # The faces as they are drawn: surprise, delight and blink held, and the picture looked at.
    add_test(NAME faces
      COMMAND ${XVFB_RUN} -a -s "-screen 0 1600x1200x24" $<TARGET_FILE:window_test> everyFaceKeepsItsHeadAndIsItsOwn)
    set_tests_properties(faces PROPERTIES TIMEOUT 120 RESOURCE_LOCK xvfb
      ENVIRONMENT "QT_QPA_PLATFORM=xcb;WAYLAND_DISPLAY=;DBUS_SESSION_BUS_ADDRESS=disabled:")
  else()
    message(WARNING "no xvfb-run: the tests window_landscape, window_portrait and faces are left out")
  endif()
endif()

# The speech helper (ear/), only where sherpa-onnx is at hand.
set(SALON_SHERPA_DIR "" CACHE PATH "Unpacked sherpa-onnx shared release, to build omasalon-ear")
if(SALON_SHERPA_DIR)
  add_subdirectory(ear)
endif()
