#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

uint64_t mul_32_full(uint32_t x, uint32_t y);
__uint128_t mul_64_full(uint64_t x, uint64_t y);

int64_t mul_32_full_signed(int32_t x, int32_t y);
__int128_t mul_64_full_signed(int64_t x, int64_t y);

#ifdef ALLOW_SIGNED_OVERFLOW
    #define MUL_32_FULL mul_32_full_signed
    #define MUL_64_FULL mul_64_full_signed
#else
    #define MUL_32_FULL mul_32_full
    #define MUL_64_FULL mul_64_full
#endif

typedef struct {
    uint64_t lo;
    uint64_t hi;
} ProductDoubleUp;

#ifdef ALLOW_SIGNED_OVERFLOW
    typedef int32_t small_uint;
    typedef int64_t prod_double_up_small;
#else
    typedef uint32_t small_uint;
    typedef uint64_t prod_double_up_small;
#endif

typedef struct { // raw with intrusive frac_bits. This type is inefficient if arrayed; use special array types.
    uint32_t bit_patt;
    size_t frac_bits;
} uint32_backed_fixed_point_intr;

typedef struct {
    uint64_t bit_patt;
    size_t frac_bits;
} uint64_backed_fixed_point_intr;

#define BIT_SIZEOF(type) (8 * sizeof(type))
extern const small_uint MAX_REP_SMALL;
extern const prod_double_up_small LO_SMALL_MASK;
extern const prod_double_up_small HI_SMALL_MASK;
 
static inline small_uint doubleup_lo_small(prod_double_up_small x)
{
#ifdef ALLOW_SIGNED_OVERFLOW
    return (small_uint)x;
#else
    return (small_uint)(x & LO_SMALL_MASK);
#endif
}
static inline small_uint doubleup_hi_small(prod_double_up_small x)
{
    return (small_uint)(x >> BIT_SIZEOF(small_uint));
}

static inline bool check_overflow_small(small_uint x, small_uint y, small_uint z)
{
    return  x < y && x < z;
}

small_uint shift_and_round_generic(ProductDoubleUp *ans, int frac_bits);
small_uint shift_and_round_special_dtypes(prod_double_up_small *ans_arr, int frac_bits);
void sign_adjust_mul_generic(ProductDoubleUp *ans, small_uint x, small_uint y);
void sign_adjust_mul_special_dtypes(prod_double_up_small *ans_arr, small_uint x, small_uint y);