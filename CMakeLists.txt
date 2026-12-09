cmake_minimum_required(VERSION 4.4)
project(truth_table_builder C)

set(CMAKE_C_STANDARD 11)

include_directories(include)

add_executable(truth_table_builder
        include/bases.h
        include/colors.h
        include/evaluator.h
        include/fictitious-variables.h
        include/file.h
        include/normal-forms.h
        include/rpn-parser.h
        include/truth-table.h
        include/variables.h
        src/bases.c
        src/evaluator.c
        src/fictitious-variables.c
        src/file.c
        src/main.c
        src/normal-forms.c
        src/rpn-parser.c
        src/truth-table.c
        src/variables.c)

set_target_properties(truth_table_builder PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_NAME "truth-table-builder"
)
