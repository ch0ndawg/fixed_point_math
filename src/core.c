#include "core.h"
#include "log.h"

uint64_t mul_32_full(uint32_t x, uint32_t y)
{
     // a 1 liner. Hopefully compiles to mul and mulh (actually maybe that's only needed)
    return (uint64_t)x * y;
}

int64_t mul_32_full_signed(int32_t x, int32_t y)
{
     // a 1 liner. Hopefully compiles to mul and mulh (actually maybe that's only needed)
    return (int64_t)x * y;
}

__uint128_t mul_64_full(uint64_t x, uint64_t y)
{
    return (__uint128_t)x * y;
}

__int128_t mul_64_full_signed(int64_t x, int64_t y)
{
    return (__int128_t)x * y;
}

const small_uint MAX_REP_SMALL = 0xFFFFFFFF;
const prod_double_up_small LO_SMALL_MASK = 0x00000000FFFFFFFFULL;
const prod_double_up_small HI_SMALL_MASK = 0xFFFFFFFF00000000ULL;


small_uint shift_and_round_generic(ProductDoubleUp *ans, int frac_bits)
{
    small_uint ans_lo = ans->lo;
    small_uint ans_hi = ans->hi;
    small_uint neg_check_mask = (small_uint)(-(ans_hi >> (BIT_SIZEOF(small_uint) - 1)) );
    log_trace("ans lo: %X\n", ans_lo);
    log_trace("ans hi: %X\n", ans_hi);
    log_trace("ans hi >> %u: %X\n", BIT_SIZEOF(small_uint) - 1, ans_hi >> (BIT_SIZEOF(small_uint) - 1));
    log_trace("neg check mask: %08X\n", neg_check_mask);
    int integer_bits = BIT_SIZEOF(small_uint) - frac_bits;

    const small_uint rounding_half_way = 1U << (frac_bits - 1);
    small_uint rounding = ans_lo & ((1U << frac_bits) - 1); /* bits to be lopped off */
    ans_lo >>= frac_bits;

    small_uint low_frac_bit_mask = MAX_REP_SMALL >> integer_bits;
    small_uint upper_bits_shifted_out = ans_hi & low_frac_bit_mask;
    ans_lo |= upper_bits_shifted_out << integer_bits;
    small_uint upper_remaining_bits = ans_hi >> frac_bits;
    upper_remaining_bits |= neg_check_mask << integer_bits;
    ans->lo = (rounding + ans_lo + (ans_lo & 1) > rounding_half_way); // round to even
    upper_remaining_bits += check_overflow_small(ans->lo, ans_lo, 1);
    return upper_remaining_bits;
}

small_uint shift_and_round_special_dtypes(prod_double_up_small *ans_arr, int frac_bits)
{
#ifndef ALLOW_SIGNED_OVERFLOW
    prod_double_up_small neg_check_mask = (prod_double_up_small)(-(*ans_arr >> (BIT_SIZEOF(prod_double_up_small) - 1)));
#endif
    const uint32_t rounding_half_way = 1U << (frac_bits - 1);
    uint32_t rounding = *ans_arr & ((1U << frac_bits) - 1); /* bits to be lopped off */
    log_trace("ans lo: %X\n", doubleup_lo_small(*ans_arr));
    log_trace("ans hi: %X\n", doubleup_hi_small(*ans_arr));
    log_trace("ans hi >> %u: %X\n", BIT_SIZEOF(small_uint) - 1, doubleup_hi_small(*ans_arr) >> BIT_SIZEOF(small_uint) - 1);
    *ans_arr >>= frac_bits;
#ifndef ALLOW_SIGNED_OVERFLOW
    log_trace("neg check mask: %08X\n", neg_check_mask);
    *ans_arr |= neg_check_mask << BIT_SIZEOF(prod_double_up_small) - frac_bits;
#endif
    *ans_arr += (rounding + (*ans_arr & 1) > rounding_half_way); /*round_away_from_zero*/
    return doubleup_hi_small(*ans_arr);
}

void sign_adjust_mul_special_dtypes(prod_double_up_small *ans_arr, small_uint x, small_uint y)
{
        *ans_arr -= (prod_double_up_small) (
            x & (small_uint)(-(y >> (BIT_SIZEOF(small_uint) - 1)))
        ) << BIT_SIZEOF(small_uint);
        *ans_arr -= (prod_double_up_small) (
            y & (small_uint)(-(x >> (BIT_SIZEOF(small_uint) - 1)))
        ) << BIT_SIZEOF(small_uint);
}

void sign_adjust_mul_generic(ProductDoubleUp *ans, small_uint x, small_uint y)
{
        ans->hi -= (
            x & (small_uint)(-(y >> (BIT_SIZEOF(small_uint) - 1)))
        );
        ans->hi -= (prod_double_up_small) (
            y & (small_uint)(-(x >> (BIT_SIZEOF(small_uint) - 1)))
        );
}