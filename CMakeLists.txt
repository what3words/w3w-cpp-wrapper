cmake_minimum_required(VERSION 3.20)

project(
    what3words-api
    VERSION 1.0.0
    DESCRIPTION "C++ wrapper for the what3words Public API"
    LANGUAGES CXX
)

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(W3W_IS_TOP_LEVEL OFF)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(W3W_IS_TOP_LEVEL ON)
endif()

option(W3W_FETCH_DEPENDENCIES "Fetch missing third-party dependencies" ON)
option(W3W_BUILD_EXAMPLES "Build what3words API examples" ${W3W_IS_TOP_LEVEL})
option(W3W_BUILD_TESTS "Build what3words API unit tests" ${W3W_IS_TOP_LEVEL})
option(W3W_BUILD_INTEGRATION_TESTS "Build live API integration tests" OFF)
option(W3W_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(W3W_ENABLE_INSTALL "Generate install and CMake package rules" ON)
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

include(cmake/Dependencies.cmake)

if(W3W_ENABLE_INSTALL AND W3W_CURL_FETCHED)
    message(
        STATUS
        "Install rules are disabled because libcurl was fetched for this build. "
        "Configure with an installed libcurl to produce a relocatable package."
    )
    set(W3W_ENABLE_INSTALL OFF)
endif()

add_library(
    what3words-api
    src/client.cpp
    src/errors.cpp
    src/models.cpp
    src/options.cpp
    src/query.cpp
    src/regex.cpp
    src/transport.cpp
)
add_library(what3words::api ALIAS what3words-api)

set_target_properties(
    what3words-api
    PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
        EXPORT_NAME api
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
        POSITION_INDEPENDENT_CODE YES
)

target_include_directories(
    what3words-api
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "$<TARGET_PROPERTY:nlohmann_json::nlohmann_json,INTERFACE_INCLUDE_DIRECTORIES>"
)

target_compile_features(what3words-api PUBLIC cxx_std_17)
target_link_libraries(what3words-api PRIVATE CURL::libcurl)
target_compile_definitions(what3words-api PRIVATE WHAT3WORDS_API_BUILDING_LIBRARY)
target_compile_definitions(
    what3words-api
    PUBLIC
        "$<$<BOOL:${BUILD_SHARED_LIBS}>:WHAT3WORDS_API_SHARED>"
    PRIVATE
        WHAT3WORDS_API_VERSION="${PROJECT_VERSION}"
)

if(MSVC)
    target_compile_options(what3words-api PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(
        what3words-api
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wsign-conversion
    )
endif()

if(W3W_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(
        what3words-api
        PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(what3words-api PUBLIC -fsanitize=address,undefined)
endif()

if(W3W_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(W3W_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(W3W_ENABLE_INSTALL)
    install(
        TARGETS what3words-api
        EXPORT what3words-api-targets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )
    install(
        DIRECTORY include/what3words
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.hpp"
    )
    install(
        EXPORT what3words-api-targets
        FILE what3words-api-targets.cmake
        NAMESPACE what3words::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/what3words-api
    )

    configure_package_config_file(
        cmake/what3words-api-config.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/what3words-api-config.cmake"
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/what3words-api
    )
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/what3words-api-config-version.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )
    install(
        FILES
            "${CMAKE_CURRENT_BINARY_DIR}/what3words-api-config.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/what3words-api-config-version.cmake"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/what3words-api
    )
endif()
