cmake_minimum_required(VERSION 3.16)
project(RoomReconstruction)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)

include_directories(vendor/GLFW/include)
include_directories(vendor/GLM)
include_directories(vendor/STB)
include_directories(src)

# Wszystkie pliki źródłowe (CONFIGURE_DEPENDS - nowe pliki są wykrywane bez ręcznego
# czyszczenia cache CMake). Każdy plik .cpp jest kompilowany osobno.
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
)

add_executable(${PROJECT_NAME} ${SOURCES})

if(MSVC)
    # pliki źródłowe są w UTF-8 (polskie komentarze)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8)
    target_compile_definitions(${PROJECT_NAME} PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

target_link_libraries(${PROJECT_NAME} ${OPENGL_LIBRARIES})
if(WIN32)
    target_link_libraries(${PROJECT_NAME} opengl32)
endif()

if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/glfw3.lib")
    target_link_libraries(${PROJECT_NAME} "${CMAKE_CURRENT_SOURCE_DIR}/lib/glfw3.lib")
else()
    # inne systemy: systemowy GLFW (np. pakiet libglfw3-dev)
    find_package(glfw3 QUIET)
    if(glfw3_FOUND)
        target_link_libraries(${PROJECT_NAME} glfw)
    endif()
endif()

# Grupowanie plików w IDE
file(GLOB CORE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.h")
file(GLOB OBJECT_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/objects/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/objects/*.h")
source_group("Core" FILES ${CORE_FILES})
source_group("Objects" FILES ${OBJECT_FILES})
source_group("Main" FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
