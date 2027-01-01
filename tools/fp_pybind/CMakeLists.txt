set(PYBIND11_FINDPYTHON ON)
find_package(pybind11 CONFIG REQUIRED)

pybind11_add_module(fp_pybind_simple fp_pybind_simple.cpp)
target_sources(fp_pybind_simple
    PRIVATE
        ../../src/abstraction.hpp
)
target_link_libraries(fp_pybind_simple
    PRIVATE
        CoreFixedPointOps
)

if(ALLOW_SIGNED_OVERFLOW)
    target_compile_definitions(fp_pybind_simple PUBLIC ALLOW_SIGNED_OVERFLOW)
endif()
    
pybind11_add_module(fp_pybind_complex fp_pybind_complex.cpp)
target_sources(fp_pybind_complex
    PRIVATE
        ../../src/abstraction.hpp
)
if(ALLOW_SIGNED_OVERFLOW)
    target_compile_definitions(fp_pybind_complex PUBLIC ALLOW_SIGNED_OVERFLOW)
endif()
 target_link_libraries(fp_pybind_complex
    PRIVATE
        CoreFixedPointOps
)
