add_library(yarn_parser OBJECT
    parser.cc
)

target_include_directories(yarn_parser PUBLIC
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/standard_library
)
