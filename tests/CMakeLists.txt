include(FetchContent)

find_package(Catch2 3.15.2 QUIET)
if(NOT Catch2_FOUND)
    if(NOT W3W_FETCH_DEPENDENCIES)
        message(FATAL_ERROR "Catch2 was not found. Install it or enable W3W_FETCH_DEPENDENCIES.")
    endif()
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.15.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(Catch2)
endif()

add_executable(
    what3words-api-tests
    unit/test_client.cpp
    unit/test_options.cpp
    unit/test_regex.cpp
)
target_link_libraries(
    what3words-api-tests
    PRIVATE
        what3words::api
        Catch2::Catch2WithMain
)
target_compile_features(what3words-api-tests PRIVATE cxx_std_17)
target_compile_definitions(
    what3words-api-tests
    PRIVATE W3W_TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
)

if(MSVC)
    target_compile_options(what3words-api-tests PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(what3words-api-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(Catch)

set(W3W_CATCH_DISCOVERY_ARGUMENTS)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.22)
    list(
        APPEND
        W3W_CATCH_DISCOVERY_ARGUMENTS
        DL_PATHS
        "$<TARGET_FILE_DIR:what3words-api>"
        "$<TARGET_FILE_DIR:Catch2::Catch2WithMain>"
        "$<TARGET_FILE_DIR:CURL::libcurl>"
    )
endif()

catch_discover_tests(
    what3words-api-tests
    ${W3W_CATCH_DISCOVERY_ARGUMENTS}
)

if(W3W_BUILD_INTEGRATION_TESTS)
    add_executable(what3words-api-live-tests integration/live.cpp)
    target_link_libraries(
        what3words-api-live-tests
        PRIVATE
            what3words::api
            Catch2::Catch2WithMain
    )
    target_compile_features(what3words-api-live-tests PRIVATE cxx_std_17)
    catch_discover_tests(
        what3words-api-live-tests
        ${W3W_CATCH_DISCOVERY_ARGUMENTS}
        PROPERTIES LABELS "live"
    )
endif()
