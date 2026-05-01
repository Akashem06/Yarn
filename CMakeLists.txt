cmake_minimum_required(VERSION 3.15)
project(YarnCompiler LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

llvm_map_components_to_libnames(LLVM_LIBS
    core
    support
    native          # host-platform codegen + asm printer
    passes          # new pass manager (optimization pipeline)
    mc              # machine code emission
)

add_custom_target(format
    COMMAND clang-format -i
        ${CMAKE_SOURCE_DIR}/core/**/*.cc
        ${CMAKE_SOURCE_DIR}/core/**/*.h
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Formatting all source files"
)

add_subdirectory(core)
add_subdirectory(runtime)


add_executable(yarn_compiler
    core/driver/main.cc
)

target_link_libraries(yarn_compiler
    yarn_lexer
    yarn_parser
    yarn_ast
    yarn_codegen
    yarn_ir
    yarn_utils
    ${LLVM_LIBS}
)

target_include_directories(yarn_compiler PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

# Let the compiler find the runtime library at link time.
target_compile_definitions(yarn_compiler PRIVATE
    YARN_RUNTIME_LIB="$<TARGET_FILE:yarn_runtime>"
)

option(ENABLE_TESTS "Enable unit tests" ON)

if (ENABLE_TESTS)
    enable_testing()
    add_subdirectory(unit_tests)

    add_custom_target(unit_test
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure --verbose
        DEPENDS yarn_unit_tests
        COMMENT "Run all unit tests with verbose output"
    )

    add_dependencies(unit_test yarn_unit_tests)
else()
    message(STATUS "Testing is disabled.")
endif()

