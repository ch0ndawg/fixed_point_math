add_executable(CoreShiftTest) # we will learn how to do real testing later
target_sources(CoreShiftTest
    PRIVATE
        test_float_compare.c
)
target_link_libraries(CoreShiftTest
    PRIVATE
        CoreFixedPointOps
)