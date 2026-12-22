cmake_minimum_required(VERSION 3.20)
project(RewindDB VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
add_library(rewinddb src/database.cpp)
target_include_directories(rewinddb PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(rewinddb PUBLIC cxx_std_20)

function(rewinddb_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()
rewinddb_warnings(rewinddb)

add_executable(rewinddb_example examples/basic.cpp)
target_link_libraries(rewinddb_example PRIVATE rewinddb)
rewinddb_warnings(rewinddb_example)

include(CTest)
if(BUILD_TESTING)
    add_executable(rewinddb_tests tests/database_tests.cpp)
    target_link_libraries(rewinddb_tests PRIVATE rewinddb)
    rewinddb_warnings(rewinddb_tests)
    foreach(case IN ITEMS missing put_get revisions validation erase bytes limits owned independent
                          history_puts historical_lookup tombstones history_validation
                          history_binary history_owned history_growth historical_state history_limits)
        add_test(NAME database.${case} COMMAND rewinddb_tests ${case})
        set_tests_properties(database.${case} PROPERTIES TIMEOUT 10)
    endforeach()
endif()
