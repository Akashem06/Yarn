add_library(yarn_utils OBJECT
    file_io.cc
    string_utils.cc
    timer.cc
)

target_include_directories(yarn_utils PUBLIC
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/standard_library
)
