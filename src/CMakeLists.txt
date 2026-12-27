add_library(CoreFixedPointOps)
target_link_libraries(CoreFixedPointOps
    PUBLIC
        FixedPointRXILogging
)
target_sources(CoreFixedPointOps
    PRIVATE
        core.c
    PUBLIC
        FILE_SET coreHeaders
        TYPE HEADERS
        FILES
            core.h
)

