add_library(yarn_lexer OBJECT
    lexer.cc
)

target_include_directories(yarn_lexer PUBLIC
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/standard_library
)
