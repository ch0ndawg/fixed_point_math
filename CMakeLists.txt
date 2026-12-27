cmake_minimum_required(VERSION 3.23)
project(FixedPointMath)

add_library(FixedPointRXILogging)
message("Using colors in logging.")
target_compile_definitions(FixedPointRXILogging
    PUBLIC LOG_USE_COLOR
)
target_sources(FixedPointRXILogging
    PRIVATE
        logging/log.c
    PUBLIC
        FILE_SET loggingHeaders
        TYPE HEADERS
        BASE_DIRS
            logging
        FILES
            logging/log.h
)

add_library(CoreFixedPointOps)
target_link_libraries(CoreFixedPointOps
    PUBLIC
        FixedPointRXILogging
)
target_sources(CoreFixedPointOps
    PRIVATE
        src/core.c
    PUBLIC
        FILE_SET coreHeaders
        TYPE HEADERS
        BASE_DIRS
            src
        FILES
            src/core.h
)

add_executable(CoreShiftTest) # we will learn how to do real testing later
target_sources(CoreShiftTest
    PRIVATE
        test/test_float_compare.c
)
target_link_libraries(CoreShiftTest
    PRIVATE
        CoreFixedPointOps
)