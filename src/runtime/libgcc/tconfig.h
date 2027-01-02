/* Target configuration for the public GCC 2.95.2 runtime.
 * 0x31D738 uses the 79-register EE frame layout. */
#ifndef KL2_LIBGCC_TCONFIG_H
#define KL2_LIBGCC_TCONFIG_H

#define inhibit_libc 1
#define PROTO(x) x
#define BITS_PER_UNIT 8
#define BITS_PER_WORD 32
#define UNITS_PER_WORD 4
#define LONG_DOUBLE_TYPE_SIZE 64
#define WORDS_BIG_ENDIAN 0
#define BYTES_BIG_ENDIAN 0
#define FLOAT_WORDS_BIG_ENDIAN 0
#define HOST_BITS_PER_WIDE_INT 64
#define HOST_WIDE_INT long
#define TARGET_MEM_FUNCTIONS 1
#define FIRST_PSEUDO_REGISTER 79
#define STACK_GROWS_DOWNWARD 1

#endif
