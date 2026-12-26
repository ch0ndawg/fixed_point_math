// #include <stdio.h>
#include "core.h"

uint64_t mul_32_full(uint32_t x, uint32_t y)
{
     // a 1 liner. Hopefully compiles to mul and mulh (actually maybe that's only needed)
    return (uint64_t)x * y;
}

__uint128_t mul_64_full(uint64_t x, uint64_t y)
{
    return (__uint128_t)x * y;
}

const small_uint MAX_REP_SMALL = 0xFFFFFFFF;
const prod_double_up_small LO_SMALL_MASK = 0x00000000FFFFFFFFULL;
const prod_double_up_small HI_SMALL_MASK = 0xFFFFFFFF00000000ULL;


small_uint shift_and_round_generic(ProductDoubleUp *ans, int frac_bits)
{
    small_uint ans_lo = ans->lo;
    small_uint ans_hi = ans->hi;
    small_uint neg_check_mask = (small_uint)(-(ans_hi >> BIT_SIZEOF(small_uint) - 1));
    // printf("ans lo: %X\n", ans_lo);
    // printf("ans hi: %X\n", ans_hi);
    // printf("ans hi >> %u: %X\n", BIT_SIZEOF(small_uint) - 1, ans_hi >> BIT_SIZEOF(small_uint) - 1);
    // printf("neg check mask: %08X\n", neg_check_mask);
    // ok can you get real logging functionality already
    int integer_bits = BIT_SIZEOF(small_uint) - frac_bits;

    small_uint un_round = ans_lo >> frac_bits - 1; // there is a problem with frac_bits = 0: we should disallow
    small_uint needs_rounding = un_round & 1;
    ans_lo = un_round >> 1;

    small_uint low_frac_bit_mask = MAX_REP_SMALL >> integer_bits;
    small_uint upper_bits_shifted_out = ans_hi & low_frac_bit_mask;
    ans_lo |= upper_bits_shifted_out << integer_bits;
    small_uint upper_remaining_bits = ans_hi >> frac_bits;
    upper_remaining_bits |= neg_check_mask << integer_bits;
    ans_lo |= upper_bits_shifted_out << integer_bits;
    ans->lo = ans_lo + (needs_rounding & (frac_bits - 1)); // round to even; parity is off by 1
    upper_remaining_bits += check_overflow_small(ans->lo, ans_lo, 1);
    return upper_remaining_bits;
}

small_uint shift_and_round_special_dtypes(prod_double_up_small *ans_arr, int frac_bits)
{
    *ans_arr >>= frac_bits - 1;
    bool needs_rounding = *ans_arr & 1;
    *ans_arr >>= 1;
#ifndef ARITH_RIGHT_SHIFT
    prod_double_up_small neg_check_mask = (prod_double_up_small)(-(*ans_arr >> BIT_SIZEOF(prod_double_up_small) - 1));
    *ans_arr |= neg_check_mask << BIT_SIZEOF(prod_double_up_small) - frac_bits;
#endif
    *ans_arr += needs_rounding & (frac_bits - 1);
    return doubleup_hi_small(*ans_arr);
}
