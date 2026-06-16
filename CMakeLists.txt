cmake_minimum_required(VERSION 3.20)
project(html2xlsx VERSION 1.0.0 LANGUAGES CXX)

# ── C++ Standard ──────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Qt MOC / RCC ──────────────────────────────────────────────────────────────
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)

# ── Compiler warnings ────────────────────────────────────────────────────────
if(MSVC)
    add_compile_options(/W3 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ── Find dependencies ────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)
find_package(LibXml2 REQUIRED)
find_package(ICU COMPONENTS uc i18n data REQUIRED)

# libxlsxwriter — try CMake config first, then fall back to manual find
find_package(unofficial-libxlsxwriter CONFIG QUIET)
if(NOT unofficial-libxlsxwriter_FOUND)
    find_package(libxlsxwriter CONFIG QUIET)
endif()

# Determine xlsxwriter target name
if(TARGET unofficial::libxlsxwriter::libxlsxwriter)
    set(XLSXWRITER_TARGET unofficial::libxlsxwriter::libxlsxwriter)
elseif(TARGET libxlsxwriter::libxlsxwriter)
    set(XLSXWRITER_TARGET libxlsxwriter::libxlsxwriter)
else()
    # No CMake config — find manually (common with vcpkg libxlsxwriter port)
    find_library(XLSXWRITER_LIBRARY_RELEASE NAMES xlsxwriter
        PATHS "${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib" NO_DEFAULT_PATH)
    find_library(XLSXWRITER_LIBRARY_DEBUG NAMES xlsxwriter
        PATHS "${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/lib" NO_DEFAULT_PATH)
    find_library(XLSXWRITER_LIBRARY NAMES xlsxwriter REQUIRED)
    find_path(XLSXWRITER_INCLUDE_DIR NAMES xlsxwriter.h REQUIRED)
    add_library(xlsxwriter::xlsxwriter UNKNOWN IMPORTED)
    if(XLSXWRITER_LIBRARY_RELEASE)
        set_property(TARGET xlsxwriter::xlsxwriter PROPERTY IMPORTED_LOCATION "${XLSXWRITER_LIBRARY_RELEASE}")
    else()
        set_property(TARGET xlsxwriter::xlsxwriter PROPERTY IMPORTED_LOCATION "${XLSXWRITER_LIBRARY}")
    endif()
    if(XLSXWRITER_LIBRARY_DEBUG)
        set_property(TARGET xlsxwriter::xlsxwriter PROPERTY IMPORTED_LOCATION_DEBUG "${XLSXWRITER_LIBRARY_DEBUG}")
    endif()
    set_target_properties(xlsxwriter::xlsxwriter PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${XLSXWRITER_INCLUDE_DIR}"
    )
    set(XLSXWRITER_TARGET xlsxwriter::xlsxwriter)
    message(STATUS "Using manually found xlsxwriter: ${XLSXWRITER_LIBRARY}")
endif()

# ── Source files ──────────────────────────────────────────────────────────────
set(CORE_SOURCES
    src/core/EncodingDetector.cpp
    src/core/HtmlParser.cpp
    src/core/XlsxWriter.cpp
    src/core/ConversionJob.cpp
)

set(UI_SOURCES
    src/ui/MainWindow.cpp
    src/ui/DropZone.cpp
    src/ui/ProgressPanel.cpp
    src/ui/LiveLog.cpp
    src/ui/SettingsPanel.cpp
    src/ui/PreviewWidget.cpp
)

set(UTIL_SOURCES
    src/utils/FileUtils.cpp
    src/utils/Logger.cpp
)

set(ALL_SOURCES
    src/main.cpp
    ${CORE_SOURCES}
    ${UI_SOURCES}
    ${UTIL_SOURCES}
    resources/app.qrc
)

# ── Main executable ──────────────────────────────────────────────────────────
add_executable(html2xlsx WIN32 ${ALL_SOURCES})

target_include_directories(html2xlsx PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${LIBXML2_INCLUDE_DIRS}
)

target_link_libraries(html2xlsx PRIVATE
    Qt6::Widgets
    Qt6::Concurrent
    LibXml2::LibXml2
    ${XLSXWRITER_TARGET}
    ICU::uc
    ICU::i18n
    ICU::data
)

# Link Windows DWM for frameless window shadow
if(WIN32)
    target_link_libraries(html2xlsx PRIVATE dwmapi)
endif()

# ── Tests ─────────────────────────────────────────────────────────────────────
option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)

    # Test: Encoding
    add_executable(test_encoding tests/test_encoding.cpp src/core/EncodingDetector.cpp)
    target_include_directories(test_encoding PRIVATE src)
    target_link_libraries(test_encoding PRIVATE Qt6::Test Qt6::Widgets ICU::uc ICU::i18n ICU::data)
    add_test(NAME test_encoding COMMAND test_encoding)

    # Test: Parser
    add_executable(test_parser tests/test_parser.cpp
        src/core/HtmlParser.cpp src/core/EncodingDetector.cpp)
    target_include_directories(test_parser PRIVATE src ${LIBXML2_INCLUDE_DIRS})
    target_link_libraries(test_parser PRIVATE Qt6::Test Qt6::Widgets LibXml2::LibXml2
        ICU::uc ICU::i18n ICU::data)
    add_test(NAME test_parser COMMAND test_parser)

    # Test: Writer
    add_executable(test_writer tests/test_writer.cpp src/core/XlsxWriter.cpp)
    target_include_directories(test_writer PRIVATE src)
    target_link_libraries(test_writer PRIVATE Qt6::Test Qt6::Widgets ${XLSXWRITER_TARGET})
    add_test(NAME test_writer COMMAND test_writer)

    # Test: Full conversion
    add_executable(test_conversion tests/test_conversion.cpp
        ${CORE_SOURCES} ${UTIL_SOURCES})
    target_include_directories(test_conversion PRIVATE src ${LIBXML2_INCLUDE_DIRS})
    target_link_libraries(test_conversion PRIVATE Qt6::Test Qt6::Widgets Qt6::Concurrent
        LibXml2::LibXml2 ${XLSXWRITER_TARGET} ICU::uc ICU::i18n ICU::data)
    add_test(NAME test_conversion COMMAND test_conversion)
endif()

# ── Install rules ─────────────────────────────────────────────────────────────
install(TARGETS html2xlsx RUNTIME DESTINATION bin)
