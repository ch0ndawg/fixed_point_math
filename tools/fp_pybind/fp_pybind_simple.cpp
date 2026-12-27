#include <pybind11/pybind11.h>
#include "abstraction.hpp"
#include "log.h"

namespace py = pybind11;

PYBIND11_MODULE(fp_pybind_simple, m, py::mod_gil_not_used()) {
    m.doc() = "Simple pybind11 plugin for fixed point numbers. Only defines a few options, mutiples of 8."; // optional module docstring
    py::class_<uint32_backed_fixed_point<8>>(m, "CFixedPoint32_8")
        .def(py::init<uint32_t>())
        .def("__add__", &uint32_backed_fixed_point<8>::operator+)
        .def("__sub__", &uint32_backed_fixed_point<8>::operator-)
        .def("__mul__", &uint32_backed_fixed_point<8>::operator*)
        .def("__float__", [&](const uint32_backed_fixed_point<8>& self){ return ((double)(self.rep) - (1 << 31))/(1 << 8); });
    py::class_<uint32_backed_fixed_point<16>>(m, "CFixedPoint32_16")
        .def(py::init<uint32_t>())
        .def("__add__", &uint32_backed_fixed_point<16>::operator+)
        .def("__sub__", &uint32_backed_fixed_point<16>::operator-)
        .def("__mul__", &uint32_backed_fixed_point<16>::operator*)
        .def("__float__", [&](const uint32_backed_fixed_point<16>& self){ return ((double)(self.rep) - (1 << 31))/(1 << 16); });
    py::class_<uint32_backed_fixed_point<24>>(m, "CFixedPoint32_24")
        .def(py::init<uint32_t>())
        .def("__add__", &uint32_backed_fixed_point<24>::operator+)
        .def("__sub__", &uint32_backed_fixed_point<24>::operator-)
        .def("__mul__", &uint32_backed_fixed_point<24>::operator*)
        .def("__float__", [&](uint32_backed_fixed_point<24>& self){ return ((double)(self.rep) - (1 << 31))/(1 << 24); });
}
