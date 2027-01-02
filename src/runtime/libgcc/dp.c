/* Public libgcc 2.95.2. See docs/toolchain.md for provenance and COPYING. */
/* The EE unpackers handle exponent zero separately. */
#define US_SOFTWARE_GOFAST
#define FLOAT_BIT_ORDER_MISMATCH
#define FINE_GRAINED_LIBRARIES
#define L_pack_df
#define L_mul_df
#define L_addsub_df
#define L_div_df
#define L_fpcmp_parts_df
#define L_compare_df
#define L_si_to_df
#define L_negate_df
#define L_make_df
#define L_df_to_si
#define L_df_to_usi
#define L_df_to_sf
#include <gcc/config/fp-bit.c>
