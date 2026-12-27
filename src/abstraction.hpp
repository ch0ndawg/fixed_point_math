extern "C" {
    #include "core.h"
    #include "log.h"
}
#include <cmath>
#include <complex>

// basic templated static class.. header only
// we will give more sophisticated stuff here later
template<int frac_bits>
class uint32_backed_fixed_point {
public:
    static constexpr int frac_bits_param = frac_bits;
    uint32_t rep;
    uint32_backed_fixed_point<frac_bits> operator+(uint32_backed_fixed_point<frac_bits> other) const {
        return { rep + other.rep };
    }
    uint32_backed_fixed_point<frac_bits> operator-(uint32_backed_fixed_point<frac_bits> other) const {
        return { rep - other.rep };
    }
    uint32_backed_fixed_point<frac_bits> operator*(uint32_backed_fixed_point<frac_bits> other) const {
        uint64_t ans_arr = mul_32_full(rep, other.rep);
        sign_adjust_mul_special_dtypes(&ans_arr, rep, other.rep);
        shift_and_round_special_dtypes(&ans_arr, frac_bits);
        return { doubleup_lo_small(ans_arr) };
    }

    static uint32_backed_fixed_point<frac_bits> from_double(double other) {
        return { (uint32_t)std::lrint(other * (1U << frac_bits)) };
    }

    double to_double() const {
         return (rep - 2.0*(rep & (1U << 31)))/(1U << frac_bits); 
    }
};


template<int frac_bits>
class uint32_backed_complex_fixed_point {
public:
    static constexpr int frac_bits_param = frac_bits;
    uint32_backed_fixed_point<frac_bits> real;
    uint32_backed_fixed_point<frac_bits> imag;
/*    constexpr uint32_backed_complex_fixed_point(
        const uint32_backed_fixed_point<frac_bits>& r,
        const uint32_backed_fixed_point<frac_bits>& i) : real(r), imag(i) {} */
    uint32_backed_complex_fixed_point<frac_bits> operator+(const uint32_backed_complex_fixed_point<frac_bits> &other) const {
        return { real + other.real, imag + other.imag };
    }
    uint32_backed_complex_fixed_point<frac_bits> operator-(const uint32_backed_complex_fixed_point<frac_bits> &other) const {
        return { real - other.real, imag - other.imag };
    }
    uint32_backed_complex_fixed_point<frac_bits> operator*(const uint32_backed_complex_fixed_point<frac_bits> &other) const {
        return {
            real * other.real - imag * other.imag,
            real * other.imag + imag * other.real};
    }
    std::complex<double> to_complex() const {
        return {real.to_double(), imag.to_double()};
    }
    static uint32_backed_complex_fixed_point<frac_bits> from_complex(const std::complex<double>& c) {
        return {
            uint32_backed_fixed_point<frac_bits>::from_double(c.real()),
            uint32_backed_fixed_point<frac_bits>::from_double(c.imag())};
    }
};
