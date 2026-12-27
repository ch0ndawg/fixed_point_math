add_library(FixedPointRXILogging)
message("Using colors in logging.")
target_compile_definitions(FixedPointRXILogging
    PUBLIC LOG_USE_COLOR
)
target_sources(FixedPointRXILogging
    PRIVATE
        log.c
    PUBLIC
        FILE_SET loggingHeaders
        TYPE HEADERS
        FILES
            log.h
)