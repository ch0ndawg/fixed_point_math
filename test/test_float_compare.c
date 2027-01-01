#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "core.h"
#include "log.h"

// with the implicit one
#define FLOAT_MANT_BITS 24
#define INT_BITS BIT_SIZEOF(small_uint) - FLOAT_MANT_BITS

#define ALLOC_AND_CHECK(var, type, count) do { \
    var = malloc(sizeof(type)*count); \
    if (var == NULL) { \
        log_fatal("NOT ENOUGH MEMORY FOR " #count " ITEMS OF TYPE " #type "!\n"); \
        exit(EXIT_FAILURE); \
    } else { \
        log_info("ALLOCATED MEMORY FOR " #count " ITEMS OF TYPE " #type " and assigned to " #var "!\n"); \
    } \
} while (0)

#define NUM_TESTS 10000
int main(int argc, char** argv)
{
    small_uint *big_randint_array; 
    small_uint *big_randint_array_2; 
    small_uint *big_fixpt_array;
    small_uint *big_fixpt_array_2;
    small_uint *big_fixpt_array_result;
    double *big_doub_array;
    double *big_doub_array_2;
    double *big_doub_array_result;
    float *big_float_array;
    float *big_float_array_2;
    float *big_float_array_result;
    double *big_doub_array_result_comparison;

    log_set_level(LOG_TRACE);
    srand(time(NULL));
    ALLOC_AND_CHECK(big_randint_array, small_uint, NUM_TESTS);
    ALLOC_AND_CHECK(big_randint_array_2, small_uint, NUM_TESTS);
    ALLOC_AND_CHECK(big_fixpt_array, small_uint, NUM_TESTS);
    ALLOC_AND_CHECK(big_fixpt_array_2, small_uint, NUM_TESTS);
    ALLOC_AND_CHECK(big_fixpt_array_result, small_uint, NUM_TESTS);
    ALLOC_AND_CHECK(big_doub_array, double, NUM_TESTS);
    ALLOC_AND_CHECK(big_doub_array_2, double, NUM_TESTS);
    ALLOC_AND_CHECK(big_doub_array_result, double, NUM_TESTS);
    ALLOC_AND_CHECK(big_float_array, float, NUM_TESTS);
    ALLOC_AND_CHECK(big_float_array_2, float, NUM_TESTS);
    ALLOC_AND_CHECK(big_float_array_result, float, NUM_TESTS);
    ALLOC_AND_CHECK(big_doub_array_result_comparison, double, NUM_TESTS);

    for (int i = 0; i < NUM_TESTS; i++) {
        big_randint_array[i] = rand();
        big_randint_array_2[i] = rand();
    }
    for (int i = 0; i < NUM_TESTS; i++) {
        // the reason for this is that to test multiplication, we want to ensure
        big_doub_array[i] = 0.5 - (double)big_randint_array[i]/(1 << BIT_SIZEOF(small_uint) - 1);
        big_doub_array_2[i] = 0.5 - (double)big_randint_array_2[i]/(1 << BIT_SIZEOF(small_uint) - 1);
        big_float_array[i] = (float)big_doub_array[i]; // always rounds
        big_float_array_2[i] = (float)big_doub_array_2[i]; // always rounds
        big_doub_array[i]= big_float_array[i]; // use the "float" as the definitive; their product as a double will be the reference
        big_doub_array_2[i]= big_float_array_2[i];
        big_fixpt_array[i] = (small_uint)(big_float_array[i] * (1 << FLOAT_MANT_BITS));
        big_fixpt_array_2[i] = (small_uint)(big_float_array_2[i] * (1 << FLOAT_MANT_BITS));
    }
    for (int i = 0; i < NUM_TESTS; i++) {
        big_doub_array_result[i] = big_doub_array[i] * big_doub_array_2[i];
        big_float_array_result[i] = big_float_array[i] * big_float_array_2[i];
        prod_double_up_small prod = mul_64_full(big_fixpt_array[i], big_fixpt_array_2[i]);
        small_uint overflow = shift_and_round_special_dtypes(&prod, FLOAT_MANT_BITS);
        if (!overflow) {
            big_fixpt_array_result[i] = doubleup_lo_small(prod);
            big_doub_array_result_comparison[i] = (double)big_fixpt_array_result[i]/(1 << FLOAT_MANT_BITS);
        } else {
            log_error("Overflow occurred at position %d; double val is %.16f.\n", i, big_doub_array[i]);
        }
    }
    int discrepancies = 0;
    int fix_more_accurate_count = 0;
    int fix_less_accurate_when_ge_1 = 0;
    for (int i = 0; i < NUM_TESTS; i++) {
        double d_result = big_doub_array_result[i];
        double d_1 = big_doub_array[i];
        double d_2 = big_doub_array_2[i];
        double f_result = big_float_array_result[i];
        double fix_result = big_doub_array_result_comparison[i];
        double fix_1 = (double)big_fixpt_array[i]/(1 << FLOAT_MANT_BITS);
        double fix_2 = (double)big_fixpt_array_2[i]/(1 << FLOAT_MANT_BITS);
        double float_1 = (double)big_float_array[i];
        double float_2 = (double)big_float_array_2[i];
        bool fix_more_accurate;
        if (fix_result != f_result) {
            discrepancies++;
            double f_error = fabs(d_result - f_result);
            double fix_error = fabs(d_result - fix_result);
            fix_more_accurate = f_error > fix_error;
            fix_more_accurate_count += fix_more_accurate;
            if (!fix_more_accurate) {
                if (fix_result >= 1.0) {
                    fix_less_accurate_when_ge_1++;
                    log_debug("fixed point result is >= 1.0 in magnitude!\n");
                }
                log_debug(
                    "fixed point result is less accurate at element %d:\n"
                    "double result: %.16f; hex %.14a; op1 %.14a; op2 %.14a\n"
                    "fix    result: %.16f; hex %.14a; op1 %.14a; op2 %.14a\n"
                    "float  result: %.16f; hex %.14a; op1 %.14a; op2 %.14a\n"
                    "fix     error: %.16f; hex %.14a\n"
                    "float   error: %.16f; hex %.14a\n\n",
                    i, d_result, d_result, d_1, d_2,
                    fix_result, fix_result, fix_1, fix_2, f_result, f_result, float_1, float_2,
                    fix_error, fix_error, f_error, f_error
                );
            }
        }
    }
    log_info("total discrepancies: %d\n", discrepancies);
    log_info("total more accurate: %d\n", fix_more_accurate_count);
    log_info("total less accurate: %d\n", discrepancies - fix_more_accurate_count);
    log_info("total less accurate AND mag >= 1: %d\n", fix_less_accurate_when_ge_1);
    if (fix_less_accurate_when_ge_1 > 0) {
        log_error("Test FAILED: accuracy loss can only happen if magnitude is less than 1.\n");
        return EXIT_FAILURE;
    } else {
        log_info("PASS\n");
    }
    return EXIT_SUCCESS;
}
