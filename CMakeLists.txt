cmake_minimum_required(VERSION 3.16)

if(ESP_PLATFORM)
    # Build as an ESP-IDF component
    idf_component_register(
        SRC_DIRS "src/ilbc_src"
        INCLUDE_DIRS "src"
    )
else()
    project(codec-ilbc C CXX)

    file(GLOB ILBC_SOURCES CONFIGURE_DEPENDS src/ilbc_src/*.c)
    add_library(codec-ilbc STATIC ${ILBC_SOURCES})
    target_include_directories(codec-ilbc PUBLIC src)

    # math library, where it is separate
    find_library(MATH_LIBRARY m)
    if(MATH_LIBRARY)
        target_link_libraries(codec-ilbc PUBLIC ${MATH_LIBRARY})
    endif()

    # build the tests only if this is not included by another project
    if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
        include(CTest)
        if(BUILD_TESTING)
            add_subdirectory(tests)
        endif()
    endif()
endif()
