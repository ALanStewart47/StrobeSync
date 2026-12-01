cmake_minimum_required(VERSION 3.21)
project(StrobeSync VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
include(CTest)

add_library(strobesync_timing STATIC src/core/timing.cpp)
target_include_directories(strobesync_timing PUBLIC src)
set_target_properties(strobesync_timing PROPERTIES AUTOMOC OFF)

add_library(strobesync_widgets STATIC
    src/ui/dashboard.cpp
    src/ui/theme.cpp
    src/ui/waveform.cpp
)
target_link_libraries(strobesync_widgets PUBLIC strobesync_timing Qt6::Widgets)

qt_add_executable(StrobeSync src/main.cpp resources/app.qrc)
target_link_libraries(StrobeSync PRIVATE strobesync_widgets)
set_target_properties(StrobeSync PROPERTIES
    WIN32_EXECUTABLE TRUE MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME StrobeSync
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
)
if(WIN32)
    enable_language(RC)
    configure_file(resources/windows.rc.in "${CMAKE_CURRENT_BINARY_DIR}/windows.rc" @ONLY)
    target_sources(StrobeSync PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/windows.rc")
endif()
install(TARGETS StrobeSync RUNTIME DESTINATION . BUNDLE DESTINATION .)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(strobesync_tests tests/calculator_test.cpp resources/app.qrc)
    target_link_libraries(strobesync_tests PRIVATE strobesync_widgets Qt6::Test)
    foreach(scale IN ITEMS 1 1.25 1.5 2)
        add_test(NAME calculator-scale-${scale} COMMAND strobesync_tests -o -,txt)
        set_tests_properties(calculator-scale-${scale} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=${scale}")
        if(WIN32)
            set_property(TEST calculator-scale-${scale} APPEND PROPERTY
                ENVIRONMENT "QT_QPA_FONTDIR=$ENV{SystemRoot}/Fonts" "QT_FORCE_STDERR_LOGGING=1")
        endif()
    endforeach()
endif()
