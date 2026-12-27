cmake_minimum_required(VERSION 3.23)
project(FixedPointMath)
add_library(FixedPointRXILogging)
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
    PRIVATE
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