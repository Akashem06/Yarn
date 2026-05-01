find_package(GTest REQUIRED)

file(GLOB TEST_SOURCES "test_*.cc")

add_executable(yarn_unit_tests
    ${TEST_SOURCES}
)

target_link_libraries(yarn_unit_tests
    GTest::GTest
    GTest::Main
    yarn_lexer
    yarn_parser
    yarn_ast
    yarn_codegen
    yarn_ir
    yarn_utils
    ${LLVM_LIBS}
)

target_include_directories(yarn_unit_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

add_test(NAME UnitTests COMMAND yarn_unit_tests)
