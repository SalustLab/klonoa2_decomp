/* Public libgcc 2.95.2. See docs/toolchain.md for provenance and COPYING. */
/* The EE unpackers handle exponent zero separately. */
#define US_SOFTWARE_GOFAST
#define FLOAT_BIT_ORDER_MISMATCH
#define FINE_GRAINED_LIBRARIES
#define FLOAT
#define L_pack_sf
#define L_mul_sf
#define L_addsub_sf
#define L_div_sf
#define L_fpcmp_parts_sf
#define L_compare_sf
#define L_si_to_sf
#define L_negate_sf
#define L_make_sf
#define L_sf_to_si
#define L_sf_to_usi
#define L_sf_to_df
#include <gcc/config/fp-bit.c>
