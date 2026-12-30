set(UNIT_TESTING_DATA_PATH "${CMAKE_CURRENT_SOURCE_DIR}/data")
set(UNIT_TESTING_DATA_OUTPUT_PATH "${CMAKE_BINARY_DIR}/unit_testing_output")
set(UNIT_TESTING_DATA_COPY_PATH "${CMAKE_BINARY_DIR}/unit_testing_data")

# replace path on Windows with backslash
if (MSVC)
    string(REPLACE "/" "\\\\" UNIT_TESTING_DATA_PATH ${UNIT_TESTING_DATA_PATH})
    string(REPLACE "/" "\\\\" UNIT_TESTING_DATA_OUTPUT_PATH ${UNIT_TESTING_DATA_OUTPUT_PATH})
    string(REPLACE "/" "\\\\" UNIT_TESTING_DATA_COPY_PATH ${UNIT_TESTING_DATA_COPY_PATH})
    if (${UNIT_TESTING_DATA_PRIVATE})
        string(REPLACE "/" "\\\\" UNIT_TESTING_DATA_PRIVATE ${UNIT_TESTING_DATA_PRIVATE})
    endif ()
endif ()

configure_file("test_param.h.in" "${CMAKE_BINARY_DIR}/test_param.h" @ONLY)
include_directories(${CMAKE_BINARY_DIR})


add_executable(UnitTests
        main.cpp
        test.cpp
        test_columntype.cpp
        test_gisdataprovider.cpp
        test_importexport.cpp
        test_queryhistoryfile.cpp
        test_querylistfile.cpp )
#         $<TARGET_OBJECTS:${PROJECT_NAME}_lib>)
find_package(GTest REQUIRED CONFIG)
target_link_libraries(UnitTests "${PROJECT_NAME}_lib" GTest::gtest)
add_test(NAME test COMMAND UnitTests)

# suppressing warning for missing PDB files for linked libs
if (MSVC)
    set_target_properties(UnitTests PROPERTIES LINK_FLAGS "/ignore:4099")
endif ()
