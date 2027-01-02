#pragma once

static char *CUSTOM_KERNEL = R"MPS_MANDEL(
#include <metal_stdlib>
using namespace metal;

/* rudimentary abstractionless Mandelbrot */
typedef int int32;
typedef long int64;

struct double_product_up {
    int64 lo;
    int64 hi;
};

struct int_complex_128 {
    int64 re;
    int64 im;
};

double_product_up mul_64_full(int64 a, int64 b)
{
    const int32 max_bits = 64;
    const int32 half_max_bits = max_bits >> 1;
    const int64 half_oipi = (1L << half_max_bits) - 1;
    double_product_up ans = {0, 0};

    // preserves the sign (but note that left shift into the sign bit is actually undefined
    int64 low_a = (a << half_max_bits) >> half_max_bits;
    int64 hi_a = (a >> half_max_bits) + (low_a < 0); // this reinterprets any low_a occurring in upper half as sign
    
    int64 low_b = (b << half_max_bits) >> half_max_bits;
    int64 hi_b = (b >> half_max_bits) + (low_b < 0);

    int64 mid = low_a * low_b;
    ans.lo = mid & half_oipi; // mask off lower part of `mid` (actually unsigned)
    mid >>= half_max_bits; // shift mid itself
    int64 hia_lowb = hi_a * low_b;
    int64 mid_hialowb = mid + hia_lowb;
    
    int64 hib_lowa = hi_b * low_a;
    mid = mid_hialowb + hib_lowa;

    int64 carry = (
        // if both are nonnegative but sum to negative, register +1
        // or if both are negative but sum to nonnegative, register -1
        // conditions are disjoint so cancellations should not occur
        (int64)((mid < 0) && (mid_hialowb >= 0) && (hib_lowa >= 0)) -
        (int64)((mid >= 0) && (mid_hialowb < 0) && (hib_lowa < 0))
    );
    
    // fill upper half of the final product with low mid
    ans.lo |= (mid << half_max_bits);
    ans.hi = mid >> half_max_bits; // fill the answer with high mid
    ans.hi += hi_a * hi_b + carry; // add product of high to complete Cauchy product
    return ans;
}

void shift(thread double_product_up &ans, int32 frac_bits)
{
    const int32 max_bits = 64;
    const int64 low_frac_bit_mask = (1L << frac_bits) - 1; 
    int32 integer_bits = max_bits - frac_bits;
    int64 rounding = ans.lo & low_frac_bit_mask;
    int64 round_half_way = 1L << (frac_bits - 1);
    ans.lo >>= frac_bits;
    
    const int64 low_frac_ibit_mask = (1L << integer_bits) - 1;
    ans.lo &= low_frac_ibit_mask; // clear arithmetic shift
    int64 upper_bits_shifted_out = ans.hi & low_frac_bit_mask;
    ans.lo |= upper_bits_shifted_out << integer_bits;
    ans.lo += (rounding + (ans.lo & 1) > round_half_way);
}

void add_double_up(thread double_product_up &result, thread const double_product_up &result2)
{
    result.hi += (result.lo < 0); // sign representation
    double_product_up old_result = result;
    result.lo = old_result.lo + result2.lo;
    int64 carry = (
        ((result.lo < 0) && (old_result.lo > 0) && (result2.lo > 0)) -
        ((result.lo > 0) && (old_result.lo < 0) && (result2.lo < 0))
    );
    result.hi = old_result.hi + result2.hi + carry + (result2.lo < 0);
    result.hi -= (result.lo < 0); // undo sign funny
}

void add_double_up_b(thread double_product_up &result, int64 b, int frac_bits)
{
    // shift b up by frac_bits, but it needs to be split across the upper and lower halves
    const int32 integer_bits = 64 - frac_bits;
    double_product_up result2 = { .hi = b >> integer_bits, .lo = b << frac_bits };
    add_double_up(
        result,
        result2
    );
}

int64 fma3_real(int64 x, int64 y, int64 z, int64 w, int64 b, int32 frac_bits)
{
    double_product_up result = mul_64_full(x, y);
    double_product_up result2 = mul_64_full(z, w);
    // this is as opposed to:
    // shift(result, frac_bits);
    // shift(result2, frac_bits);
    // result.lo += result2.lo + b;

    add_double_up(result, result2); // add both parts and carry
    add_double_up_b(result, b, frac_bits); // add both parts and carry
    shift(result, frac_bits); // shift it
    return result.lo;
}

int64 mag2(int_complex_128 z, const int32 frac_bits)
{
    return fma3_real(z.re, z.re, z.im, z.im, 0, frac_bits);
}

int_complex_128 fma_sq(int_complex_128 z, const int_complex_128 c, const int32 frac_bits)
{
    return {
        fma3_real(z.re, z.re, -z.im, z.im, c.re, frac_bits),
        fma3_real(z.re, z.im, z.im, z.re, c.im, frac_bits)
    };
}


/// Mandelbrot computation function
[[host_name("mandel_kernel_int64")]]
kernel void mandel_kernel_int64(constant int64* inC [[buffer(0)]],
                                device int64* dwell [[buffer(1)]],
                                constant int32& frac_bits [[buffer(2)]],
                                constant int32& maxIter [[buffer(3)]],
                                constant int32& bailout [[buffer(4)]],
                                uint index [[thread_position_in_grid]])
{
    // actually dwell could be int32 but we will need to look up how to torch.empty in C++
    // the for-loop is replaced with a collection of threads, each of which
    // calls this function.
    // assumption: inX is a stacked real/im in axis -1 (we didn't check exactly how this worked, but we should ensure torch.stack on axis -1)
    int iter = 1; // inA[index] + inB[index];
    const int_complex_128 c = { inC[2 * index], inC[2 * index + 1] };
    const int64 adjusted_bailout = (int64)bailout << frac_bits;
    int_complex_128 z = c;

    for (; iter < maxIter; iter++) {
        z = fma_sq(z, c, frac_bits);
        if (mag2(z, frac_bits) > adjusted_bailout)
            break;
    }
    dwell[index] = iter;
    // debug
    // dwell[2*index] = z.re;
    // dwell[2*index+1] = z.im;
}
)MPS_MANDEL";