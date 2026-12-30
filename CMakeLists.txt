# CMAKE BUILD FILE FOR TOOLBASVIEW
# (c) Copyright 2022 Terranum
cmake_minimum_required(VERSION 3.15)

PROJECT("ToolBasView")
ADD_DEFINITIONS(-DEMBEDDED_LIBRARY)

# C++ standard: given by the Conan toolchain (compiler.cppstd), GDAL from
# conancenter needs C++20.
if (NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 20)
endif ()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# using git version
set(${PROJECT_NAME}_MAJOR_VERSION "1")
set(${PROJECT_NAME}_MINOR_VERSION "6")
include(build/cmake/version.cmake)

# defining cmake version for installer mainly
set(CMAKE_PROJECT_VERSION_MAJOR ${${PROJECT_NAME}_MAJOR_VERSION})
set(CMAKE_PROJECT_VERSION_MINOR ${${PROJECT_NAME}_MINOR_VERSION})
set(CMAKE_PROJECT_VERSION_PATCH ${GIT_NUMBER})
include_directories(${CMAKE_CURRENT_BINARY_DIR})

# Dependencies (Conan 2: CMakeDeps + CMakeToolchain, see conanfile.py)
find_package(wxWidgets REQUIRED CONFIG)
find_package(GDAL REQUIRED CONFIG)
find_package(geos REQUIRED CONFIG)
find_package(mariadb-embedded REQUIRED CONFIG)
find_package(CURL REQUIRED CONFIG)

# Executables in <build>/bin and libraries in <build>/lib (as with Conan 1),
# also for the multi-config generators (Visual Studio).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
foreach (OUTPUTCONFIG ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER ${OUTPUTCONFIG} OUTPUTCONFIG)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${OUTPUTCONFIG} ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${OUTPUTCONFIG} ${CMAKE_BINARY_DIR}/lib)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${OUTPUTCONFIG} ${CMAKE_BINARY_DIR}/lib)
endforeach ()

if (APPLE)
    set(CMAKE_INSTALL_RPATH "@executable_path")
    # Same rpath in the build tree: fixup_bundle() removes the rpaths of the bundle
    # in <build>/bin, "cmake --install" would fail to remove them a second time.
    set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
else ()
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
endif ()

#Export compile commands (for sourcetrail)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#source files
SET(LIB_FILES
        "src/addspatialdata_dlg.cpp"
        "src/changecolumn_dlg.cpp"
        "src/columntype.cpp"
        "src/database.cpp"
        "src/databaseoperation.cpp"
        "src/databaseresult.cpp"
        "src/deletetabledata_dlg.cpp"
        "src/dialogs.cpp"
        "src/dlg_operation.cpp"
        "src/exportcsv_dlg.cpp"
        "src/gisdataprovider.cpp"
        "src/gridoperation.cpp"
        "src/queryhistoryfile.cpp"
        "src/querylistfile.cpp"
        "src/querylisttree.cpp"
        "src/resultsframe.cpp"
        "src/searchspatialpoint_dlg.cpp"
        "src/tableexport.cpp"
        "src/textimport.cpp"
        "src/xlsxexport.cpp"
        "src/frameabout.cpp"
        )

SET(SRC_FILES
        "src/toolbasapp.cpp"
        "src/toolbaseframe.cpp"
        "src/toolbarbitmaps.cpp"
        )

INCLUDE_DIRECTORIES("${CMAKE_SOURCE_DIR}/src/")
INCLUDE_DIRECTORIES("${CMAKE_SOURCE_DIR}/art/")
INCLUDE_DIRECTORIES(${PROJECT_BINARY_DIR})

# osx icon
set(MACOSX_BUNDLE_ICON_FILE art/toolbasview.icns)
set(ICON_PATH "${CMAKE_SOURCE_DIR}/art/toolbasview.icns")
set_source_files_properties(${ICON_PATH} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

# Create a library with all sources files mainly for unit testing
ADD_LIBRARY("${CMAKE_PROJECT_NAME}_lib" STATIC ${LIB_FILES})
target_link_libraries("${CMAKE_PROJECT_NAME}_lib" PUBLIC
        wxWidgets::wxWidgets
        GDAL::GDAL
        GEOS::geos_c
        mariadb-embedded::mariadb-embedded
        CURL::libcurl)

# Create the Toolbasview binary
ADD_EXECUTABLE(${CMAKE_PROJECT_NAME}
        MACOSX_BUNDLE WIN32
        ${SRC_FILES}
        ${ICON_PATH}
        src/resource.rc
        )
TARGET_LINK_LIBRARIES(${CMAKE_PROJECT_NAME} "${CMAKE_PROJECT_NAME}_lib")

# Copy plist to bundle (should be placed after add executable!
IF (APPLE)
    configure_file(build/custominfo.plist ${CMAKE_BINARY_DIR}/custominfo.plist)
    set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES MACOSX_BUNDLE_INFO_PLIST ${CMAKE_BINARY_DIR}/custominfo.plist)
ENDIF (APPLE)

# Install step for copying *dylib into application bundle on OSX and for changing their reference from
# absolute to relative
IF (APPLE)
    # change cmake_install_prefix from /usr/local to the binary directory
    set(CMAKE_INSTALL_PREFIX ${CMAKE_BINARY_DIR})
    set(APPS ${CMAKE_INSTALL_PREFIX}/bin/${CMAKE_PROJECT_NAME}.app)  # paths to executables
    set(DIRS ${CMAKE_INSTALL_PREFIX}/bin/)  # paths to executables
    INSTALL(CODE "
   include(BundleUtilities)
   fixup_bundle(\"${APPS}\"   \"\"   \"${DIRS}\")
   " COMPONENT Runtime)
ENDIF (APPLE)


# installer
#if (CREATE_INSTALLER)
#    INCLUDE("build/cmake/create_installer.cmake")
#else (CREATE_INSTALLER)
#    install(
#            TARGETS ${CMAKE_PROJECT_NAME}
#            BUNDLE DESTINATION .
#            RUNTIME DESTINATION bin
#    )
#endif (CREATE_INSTALLER)

# UNIT TEST PROGRAM
SET(USE_UNITTEST CACHE BOOL "Sould we Create the Unit Test for ${CMAKE_PROJECT_NAME}")
IF (USE_UNITTEST)
    ENABLE_TESTING()
    ADD_SUBDIRECTORY(test)
ENDIF (USE_UNITTEST)

# installer
include(build/cmake/create_installer.cmake)
