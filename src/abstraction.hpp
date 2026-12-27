extern "C" {
    #include "core.h"
    #include "log.h"
}

// basic templated static class.. header only
// we will give more sophisticated stuff here later
template<int frac_bits>
class uint32_backed_fixed_point {
    static constexpr int frac_bits_param = frac_bits;
public:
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
