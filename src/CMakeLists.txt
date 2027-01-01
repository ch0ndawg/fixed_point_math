add_library(CoreFixedPointOps)
target_link_libraries(CoreFixedPointOps
    PUBLIC
        FixedPointRXILogging
)
if(ALLOW_SIGNED_OVERFLOW)
    message("Allowing signed overflow; enables optimizations")
    target_compile_definitions(CoreFixedPointOps
        PUBLIC
            ALLOW_SIGNED_OVERFLOW
    )
endif()
target_sources(CoreFixedPointOps
    PRIVATE
        core.c
    PUBLIC
        FILE_SET coreHeaders
        TYPE HEADERS
        FILES
            core.h
)

