/* _malloc_r at 0x31F63C adds 19 and rounds down with 0xFFFFFFF0.
 * At 0x31F78C the size comparison precedes the signed long subtraction. */
#define INTERNAL_NEWLIB
#define MALLOC_ALIGNMENT 16
#define SIZE_T_SMALLER_THAN_LONG
