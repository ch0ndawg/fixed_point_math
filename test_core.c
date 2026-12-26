#include <string.h>
#include <stdio.h>
#include <math.h>
#include "core.h"

int main()
{

    /* __uint128_t result = mul_64_full(x, y);
    uint64_t arr[2] = {0, 0}; // ensure array is initialized with a known bit pattern so we detect its change
    memcpy((void*)arr, (const void*)&result, 2*sizeof(uint64_t));
    printf("x: 0x%016llx\n", x);
    printf("y: 0x%016llx\n", y);
    // recognizable result in hexadecimal, from the formula (x - 1)^2 = x^2 - 2x + 1
    printf("high: 0x%016llx\n", arr[1]);
    printf("low : 0x%016llx\n", arr[0] ); // may actually depend on the endianness of the system
    printf("%llu\n", x); // it's the Towers of Hanoi problem
    return 0;
    // on this system, the high "word" is in the higher index.
    */
    // 24 fractional bits
    double pi = 4 * atan(1.0);
    printf("pi  as  a   decimal: %.16f\n", pi);
    printf("pi as a hexadecimal: %A\n", pi);
    // 1.921fb54442d18 * 2 = 2 + 1 + (.121fb54442d18) in hex
    printf("pi with p+1 reduced to p+0: 3.%lX\n", 0x121fb54442d18UL << 1);
    uint32_t pi_fixed_24 = (uint32_t)((1 << 24)*pi + 0.5);
    printf("pi  squared  as  a  decimal: %.16f\n", pi*pi);
    printf("pi squared as a hexadecimal: %A\n", pi*pi);
    // 0X1.3BD3CC9BE45DEP+3 = 8 + 1 + 0.1BD3CC9BE45D * 8
    printf("pi squared with p+3 reduced to p+0: 9.%lX\n", 0x1BD3CC9BE45DUL << 3);
    printf("pi with fixed 24-bit digits is %X\n", pi_fixed_24);
    uint64_t pi_squared_raw_double_product = mul_32_full(pi_fixed_24, pi_fixed_24);
    printf("pi squared raw double product is %lX\n", pi_squared_raw_double_product);
    uint64_t old_pi_squared_raw_double_product = pi_squared_raw_double_product;
    uint32_t overflow_bits = shift_and_round_special_dtypes(&pi_squared_raw_double_product, /* frac_bits=*/ 24);
    uint32_t pi_squared_fixed_24 = (uint32_t)pi_squared_raw_double_product;
    printf("pi squared with fixed 24-bit digits is %X\n", pi_squared_fixed_24);
    printf("did it overflow? bit pattern of upper bits is %08X\n", overflow_bits);

    double pi_squared_double_from_fixed = (double)pi_squared_fixed_24/(double)(1 << 24);
    printf("pi squared  double  as a decimal again: %.16f\n", pi*pi);
    printf("pi squared 24 frac bits converted back: %.16f\n", pi_squared_double_from_fixed);
    printf("pi  squared  as  a product  of  floats: %.16f\n", (float)pi * (float)pi);

    printf("pi  squared  double as a hexadecimal again: %A\n", pi*pi);
    printf("pi  squared  24 frac  bits converted  back: %A\n", pi_squared_double_from_fixed);
    printf("pi  squared   as  a  product   of   floats: %A\n", (float)pi * (float)pi);
    printf("Indeed, we see that with 24 fixed fractional bits, the result is more accurate than `float`.\n");

    // test if the generic shift matches the special fast version
    ProductDoubleUp pi_squared_double_product_structure = {
        .lo = doubleup_lo_small(old_pi_squared_raw_double_product),
        .hi = doubleup_hi_small(old_pi_squared_raw_double_product),
    };

    overflow_bits = shift_and_round_generic(&pi_squared_double_product_structure, /* frac_bits = */ 24);
    uint32_t pi_squared_fixed_24_from_generic = pi_squared_double_product_structure.lo;
    printf("pi squared with fixed 24-bit digits by special method is %X\n", pi_squared_fixed_24);
    printf("pi squared with fixed 24-bit digits by generic method is %X\n", pi_squared_fixed_24_from_generic);
    printf("did it overflow? bit pattern of upper bits is %08X\n", overflow_bits);
    // printf("pi  squared  double as a hexadecimal again: %A\n", pi*pi);
    // printf("pi  squared  24 frac  bits converted  back: %A\n", pi_squared_double_from_fixed);

    return 0;
}