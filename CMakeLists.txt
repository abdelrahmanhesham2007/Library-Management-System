cmake_minimum_required(VERSION 3.16)
project(LibraryManagementSystem
        VERSION 1.0.0
        DESCRIPTION "C++ Library Management System"
        LANGUAGES CXX)

# ── C++ Standard ─────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Compiler warnings ─────────────────────────────────────────────────────────
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wno-unused-parameter)
endif()

# ── Source files ──────────────────────────────────────────────────────────────
set(SOURCES
    main.cpp
    src/Book.cpp
    src/Member.cpp
    src/Library.cpp
)

# ── Executable ────────────────────────────────────────────────────────────────
add_executable(LibraryMS ${SOURCES})

target_include_directories(LibraryMS PRIVATE include)

# ── Link std::filesystem (GCC < 9 needs explicit linking) ─────────────────────
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS "9.0")
    target_link_libraries(LibraryMS stdc++fs)
endif()

# ── Copy data directory to build output directory ─────────────────────────────
add_custom_command(TARGET LibraryMS POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:LibraryMS>/data"
    COMMENT "Ensuring data directory exists next to executable"
)

# ── Install ───────────────────────────────────────────────────────────────────
install(TARGETS LibraryMS DESTINATION bin)
install(DIRECTORY data/ DESTINATION bin/data)

# ── Print config summary ──────────────────────────────────────────────────────
message(STATUS "Build type  : ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler    : ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
