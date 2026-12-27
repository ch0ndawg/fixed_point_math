#include <pybind11/pybind11.h>
#include <pybind11/complex.h>
#include <pybind11/numpy.h>
#include <format>
#include "abstraction.hpp"

namespace py = pybind11;
// yes, there will be a nicer way to do this, eventually.
#define CREATE_UINT32_BACKED_FIXED_POINT(nbits) \
        PYBIND11_NUMPY_DTYPE(uint32_backed_fixed_point<nbits>, rep); \
        py::class_<uint32_backed_fixed_point<nbits>>(m, "CFixedPoint32_" #nbits) \
        .def(py::init<uint32_t>()) \
        .def_readwrite("rep", &uint32_backed_fixed_point<nbits>::rep) \
        .def("__add__", &uint32_backed_fixed_point<nbits>::operator+) \
        .def("__sub__", &uint32_backed_fixed_point<nbits>::operator-) \
        .def("__mul__", &uint32_backed_fixed_point<nbits>::operator*) \
        .def("__float__", &uint32_backed_fixed_point<nbits>::to_double) \
        .def("from_float", &uint32_backed_fixed_point<nbits>::from_double) \
        .def("__repr__", [](const uint32_backed_fixed_point<nbits>& self) { \
            return std::format("CFixedPoint32_" #nbits "(0x{:08x}), float rep {:.16f}", self.rep, self.to_double()); \
        })

#define CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(nbits) \
        PYBIND11_NUMPY_DTYPE(uint32_backed_complex_fixed_point<nbits>, real, imag); \
        py::class_<uint32_backed_complex_fixed_point<nbits>>(m, "CComplexFixedPoint32_" #nbits) \
        .def(py::init<const uint32_backed_fixed_point<nbits>&, const uint32_backed_fixed_point<nbits>&>()) \
        .def_readwrite("real", &uint32_backed_complex_fixed_point<nbits>::real) \
        .def_readwrite("imag", &uint32_backed_complex_fixed_point<nbits>::imag) \
        .def("__add__", &uint32_backed_complex_fixed_point<nbits>::operator+) \
        .def("__sub__", &uint32_backed_complex_fixed_point<nbits>::operator-) \
        .def("__mul__", &uint32_backed_complex_fixed_point<nbits>::operator*) \
        .def("mag2", [](const uint32_backed_complex_fixed_point<nbits> &self) \
            { return self.real * self.real + self.imag * self.imag; }) \
        .def("__complex__", &uint32_backed_complex_fixed_point<nbits>::to_complex) \
        .def("from_complex", &uint32_backed_complex_fixed_point<nbits>::from_complex) \
        .def("__repr__", [](const uint32_backed_complex_fixed_point<nbits>& self) { \
            return std::format("CComplexFixedPoint32_" #nbits"(\n  CFixedPoint32_" #nbits "(0x{:08x}), float rep {:.16f}\n" \
                               "  CFixedPoint32_" #nbits "(0x{:08x}), float rep {:.16f}\n" \
                               "                              )" \
                , self.real.rep, self.real.to_double(), self.imag.rep, self.imag.to_double()); \
        })

PYBIND11_MODULE(fp_pybind_complex, m, py::mod_gil_not_used()) {
    m.doc() = "pybind11 plugin for fixed point numbers. Defines a lot of things including complex types."; // optional module docstring
    CREATE_UINT32_BACKED_FIXED_POINT(1);
    CREATE_UINT32_BACKED_FIXED_POINT(2);
    CREATE_UINT32_BACKED_FIXED_POINT(3);
    CREATE_UINT32_BACKED_FIXED_POINT(4);
    CREATE_UINT32_BACKED_FIXED_POINT(5);
    CREATE_UINT32_BACKED_FIXED_POINT(6);
    CREATE_UINT32_BACKED_FIXED_POINT(7);
    CREATE_UINT32_BACKED_FIXED_POINT(8);
    CREATE_UINT32_BACKED_FIXED_POINT(9);
    CREATE_UINT32_BACKED_FIXED_POINT(10);
    CREATE_UINT32_BACKED_FIXED_POINT(11);
    CREATE_UINT32_BACKED_FIXED_POINT(12);
    CREATE_UINT32_BACKED_FIXED_POINT(13);
    CREATE_UINT32_BACKED_FIXED_POINT(14);
    CREATE_UINT32_BACKED_FIXED_POINT(15);
    CREATE_UINT32_BACKED_FIXED_POINT(16);
    CREATE_UINT32_BACKED_FIXED_POINT(17);
    CREATE_UINT32_BACKED_FIXED_POINT(18);
    CREATE_UINT32_BACKED_FIXED_POINT(19);
    CREATE_UINT32_BACKED_FIXED_POINT(20);
    CREATE_UINT32_BACKED_FIXED_POINT(21);
    CREATE_UINT32_BACKED_FIXED_POINT(22);
    CREATE_UINT32_BACKED_FIXED_POINT(23);
    CREATE_UINT32_BACKED_FIXED_POINT(24);
    CREATE_UINT32_BACKED_FIXED_POINT(25);
    CREATE_UINT32_BACKED_FIXED_POINT(26);
    CREATE_UINT32_BACKED_FIXED_POINT(27);
    CREATE_UINT32_BACKED_FIXED_POINT(28);
    CREATE_UINT32_BACKED_FIXED_POINT(29);
    CREATE_UINT32_BACKED_FIXED_POINT(30);
    CREATE_UINT32_BACKED_FIXED_POINT(31);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(1);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(2);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(3);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(4);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(5);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(6);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(7);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(8);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(9);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(10);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(11);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(12);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(13);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(14);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(15);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(16);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(17);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(18);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(19);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(20);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(21);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(22);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(23);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(24);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(25);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(26);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(27);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(28);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(29);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(30);
    CREATE_UINT32_BACKED_COMPLEX_FIXED_POINT(31);
    m.def("vec_add_24", py::vectorize([](uint32_t a, uint32_t b) -> uint32_t {
        return (uint32_backed_fixed_point<24>(a) + uint32_backed_fixed_point<24>(b)).rep;
    }));
    m.def("vec_mul_24", py::vectorize([](uint32_t a, uint32_t b) -> uint32_t {
        return (uint32_backed_fixed_point<24>(a) * uint32_backed_fixed_point<24>(b)).rep;
    }));
    m.def("vec_24_from_float", py::vectorize([](double a) -> uint32_t {
        return uint32_backed_fixed_point<24>::from_double(a).rep;
    }));
}
