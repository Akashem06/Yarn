add_library(yarn_ast OBJECT
    ast.cc
)

target_include_directories(yarn_ast PUBLIC
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/standard_library
)
