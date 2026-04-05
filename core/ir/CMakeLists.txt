add_library(yarn_ir OBJECT
    irgen.cc
)

target_include_directories(yarn_ir PUBLIC
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/standard_library
)
