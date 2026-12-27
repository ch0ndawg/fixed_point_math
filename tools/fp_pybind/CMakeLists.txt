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

pybind11_add_module(fp_pybind_complex fp_pybind_complex.cpp)
target_sources(fp_pybind_complex
    PRIVATE
        ../../src/abstraction.hpp
)
target_link_libraries(fp_pybind_complex
    PRIVATE
        CoreFixedPointOps
)
