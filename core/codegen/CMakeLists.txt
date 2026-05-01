add_library(yarn_codegen OBJECT
    codegen.cc
)

target_include_directories(yarn_codegen PUBLIC
    ${CMAKE_SOURCE_DIR}/core
    ${LLVM_INCLUDE_DIRS}
)
