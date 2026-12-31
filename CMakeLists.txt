cmake_minimum_required(VERSION 3.21)
project(just-play-it VERSION 0.1.0 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(GNUInstallDirs)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Svg DBus Concurrent OpenGL)
qt_standard_project_setup(REQUIRES 6.5)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MPV REQUIRED IMPORTED_TARGET mpv>=2.2)
pkg_check_modules(TAGLIB REQUIRED IMPORTED_TARGET taglib)

file(GLOB QML_FILES RELATIVE ${CMAKE_SOURCE_DIR} CONFIGURE_DEPENDS ui/*.qml)
foreach(file ${QML_FILES}) # ui/ is a source folder, not part of the module's import path
  get_filename_component(name ${file} NAME)
  set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(ui/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# Everything except main() lives in a library so the tests drive the real interface.
qt_add_library(jpi STATIC src/App.cpp src/App.h src/Paths.cpp src/Paths.h src/Fuzzy.cpp src/Fuzzy.h
  src/Thumbs.cpp src/Thumbs.h src/Desktop.cpp src/Desktop.h)
qt_add_qml_module(jpi
  URI JustPlayIt
  VERSION 1.0
  RESOURCE_PREFIX /qt/qml
  OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/JustPlayIt
  QML_FILES ${QML_FILES}
  SOURCES
    src/Player.cpp src/Player.h src/MpvItem.cpp src/MpvItem.h src/Library.cpp src/Library.h
    src/Browser.cpp src/Browser.h src/Streams.cpp src/Streams.h src/Finder.cpp src/Finder.h
    src/Waveform.cpp src/Waveform.h
  RESOURCES
    assets/just-play-it.svg
    assets/fonts/SairaSemiCondensed-Regular.ttf
    assets/fonts/SairaSemiCondensed-Medium.ttf
    assets/fonts/SairaSemiCondensed-SemiBold.ttf)
target_include_directories(jpi PUBLIC src)
target_compile_definitions(jpi PRIVATE JPI_VERSION="${PROJECT_VERSION}")
target_compile_options(jpi PRIVATE -Wall -Wextra)
target_link_libraries(jpi PUBLIC Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Svg Qt6::DBus
  Qt6::Concurrent Qt6::OpenGL PkgConfig::MPV PkgConfig::TAGLIB)

qt_add_executable(just-play-it src/main.cpp)
target_link_libraries(just-play-it PRIVATE jpi jpiplugin)

option(JPI_TESTS "Build the interface tests" OFF)
if(JPI_TESTS)
  find_package(Qt6 REQUIRED COMPONENTS Test)
  enable_testing()
  qt_add_executable(jpi-tests tests/tests.cpp)
  target_link_libraries(jpi-tests PRIVATE jpi jpiplugin Qt6::Test)
  add_test(NAME interface COMMAND jpi-tests)
endif()

install(TARGETS just-play-it RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES assets/just-play-it.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES packaging/just-play-it.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
