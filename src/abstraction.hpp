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
     uint32_backed_fixed_point<frac_bits> operator-() const {
        return { 0U - rep };
    }
    uint32_backed_fixed_point<frac_bits> operator*(uint32_backed_fixed_point<frac_bits> other) const {
        uint64_t ans_arr = mul_32_full(rep, other.rep);
        sign_adjust_mul_special_dtypes(&ans_arr, rep, other.rep);
        shift_and_round_special_dtypes(&ans_arr, frac_bits);
        return { doubleup_lo_small(ans_arr) };
    }

    uint32_backed_fixed_point<frac_bits> fma(uint32_backed_fixed_point<frac_bits> x, uint32_backed_fixed_point<frac_bits> b) const {
        uint64_t ans_arr = raw_fma(x, b);
        shift_and_round_special_dtypes(&ans_arr, frac_bits);
        return { doubleup_lo_small(ans_arr) };

    }
    uint32_backed_fixed_point<frac_bits> fma2(
        uint32_backed_fixed_point<frac_bits> x,
        uint32_backed_fixed_point<frac_bits> y,
        uint32_backed_fixed_point<frac_bits> z) const {
        uint64_t ans_arr = raw_fma2(x, y, z);
        shift_and_round_special_dtypes(&ans_arr, frac_bits);
        return { doubleup_lo_small(ans_arr) };
    }
    uint32_backed_fixed_point<frac_bits> fma3(
        uint32_backed_fixed_point<frac_bits> x,
        uint32_backed_fixed_point<frac_bits> y,
        uint32_backed_fixed_point<frac_bits> z,
        uint32_backed_fixed_point<frac_bits> b) const {
        uint64_t ans_arr = raw_fma2(x, y, z);
        ans_arr += (uint64_t)b.rep << frac_bits;
        shift_and_round_special_dtypes(&ans_arr, frac_bits);
        return { doubleup_lo_small(ans_arr) };
    }
    static uint32_backed_fixed_point<frac_bits> from_double(double other) {
        return { (uint32_t)std::lrint(other * (1U << frac_bits)) };
    }

    double to_double() const {
         return (rep - 2.0*(rep & (1U << 31)))/(1U << frac_bits); 
    }
private:
    uint64_t raw_fma(uint32_backed_fixed_point<frac_bits> x, uint32_backed_fixed_point<frac_bits> b) const {
        uint64_t ans_arr = mul_32_full(rep, x.rep);
        sign_adjust_mul_special_dtypes(&ans_arr, rep, x.rep);
        ans_arr += (uint64_t)b.rep << frac_bits;
        return ans_arr;
    }
    uint64_t raw_fma2(
        uint32_backed_fixed_point<frac_bits> x,
        uint32_backed_fixed_point<frac_bits> y,
        uint32_backed_fixed_point<frac_bits> z) const {
        uint64_t ans_arr = mul_32_full(rep, x.rep);
        uint64_t ans_arr_2 = mul_32_full(y.rep, z.rep);
        sign_adjust_mul_special_dtypes(&ans_arr, rep, x.rep);
        sign_adjust_mul_special_dtypes(&ans_arr_2, y.rep, z.rep);
        ans_arr += ans_arr_2;
        shift_and_round_special_dtypes(&ans_arr, frac_bits);
        return { doubleup_lo_small(ans_arr) };
    }

};


template<int frac_bits>
class uint32_backed_complex_fixed_point {
public:
    static constexpr int frac_bits_param = frac_bits;
    uint32_backed_fixed_point<frac_bits> real;
    uint32_backed_fixed_point<frac_bits> imag;
    uint32_backed_complex_fixed_point<frac_bits> operator+(const uint32_backed_complex_fixed_point<frac_bits> &other) const {
        return { real + other.real, imag + other.imag };
    }
    uint32_backed_complex_fixed_point<frac_bits> operator-(const uint32_backed_complex_fixed_point<frac_bits> &other) const {
        return { real - other.real, imag - other.imag };
    }
    uint32_backed_complex_fixed_point<frac_bits> operator-() const {
        return { -real, -imag };
    }
    uint32_backed_complex_fixed_point<frac_bits> operator*(const uint32_backed_complex_fixed_point<frac_bits> &other) const {
        return {
            real.fma2(other.real, -imag, other.imag),
            real.fma2(other.imag, imag, other.real)
        };
    }
    uint32_backed_complex_fixed_point<frac_bits> fma(
        const uint32_backed_complex_fixed_point<frac_bits> &z,
        const uint32_backed_complex_fixed_point<frac_bits> &b) const {
        return {
            real.fma3(z.real, -imag, z.imag, b.real),
            real.fma3(z.imag, imag, z.real, b.imag)
        };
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
