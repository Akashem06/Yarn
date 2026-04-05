add_library(yarn_driver OBJECT
    main.cc
)

target_include_directories(yarn_driver PUBLIC
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/standard_library
)
