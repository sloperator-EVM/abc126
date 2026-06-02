cmake_minimum_required(VERSION 3.16)
project(winrun C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(WINRUN_SOURCES
    src/main.c
    src/pe_parser.c
    src/memory_mapper.c
    src/relocations.c
    src/import_resolver.c
    src/runtime.c
    src/runtime_state.c
    src/signals.c
    src/log.c
    src/input_backend.c
)

file(GLOB WINRUN_BUILTIN_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/builtins/*.c")

add_executable(winrun
    ${WINRUN_SOURCES}
    ${WINRUN_BUILTIN_SOURCES}
)

target_include_directories(winrun PRIVATE include)
target_link_libraries(winrun PRIVATE dl)

add_library(winapi SHARED src/winapi_shim.c src/input_backend.c)
set_target_properties(winapi PROPERTIES
    OUTPUT_NAME winapi
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
target_include_directories(winapi PRIVATE include)

add_custom_command(TARGET winapi POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/lib"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:winapi>" "${CMAKE_CURRENT_SOURCE_DIR}/lib/$<TARGET_FILE_NAME:winapi>"
    COMMENT "Copying libwinapi.so to the repository lib/ directory for local runs"
)

install(TARGETS winrun RUNTIME DESTINATION bin)
install(TARGETS winapi LIBRARY DESTINATION lib/winrun)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(winrun PRIVATE -Wall -Wextra)
    target_compile_options(winapi PRIVATE -Wall -Wextra)
endif()
