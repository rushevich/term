cmake_minimum_required(VERSION 3.20)

project(term LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # for clangd
set(CMAKE_EXE_LINKER_FLAGS "-v")

find_package(glfw3 3.4 REQUIRED)
find_package(Freetype REQUIRED)
find_package(glm CONFIG REQUIRED)

add_library(glad STATIC ${CMAKE_SOURCE_DIR}/external/glad/src/gl.c)
target_include_directories(glad PUBLIC ${CMAKE_SOURCE_DIR}/external/glad/include)
set_target_properties(glad PROPERTIES LINKER_LANGUAGE C)

add_executable(term main.cpp )
target_include_directories(term PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(term PRIVATE glad glfw glm::glm)
target_compile_definitions(term PRIVATE GL_SILENCE_DEPRECATION)
if (Freetype_FOUND)
    target_link_libraries(term
        PRIVATE
        Freetype::Freetype
    )
endif()

target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall -Wextra -Werror -Wpedantic -Wshadow)
