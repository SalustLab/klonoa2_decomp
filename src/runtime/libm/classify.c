/* Clean-room reconstruction from SLUS_201.51. At 0x0030D1B0 only the
 * high word of the EE's little-endian double is needed. A magnitude below
 * the infinity encoding sets bit 31 when the unsigned difference wraps. */
#include <types.h>

typedef union {
    double value;
    struct {
        u32 low;
        u32 high;
    } words;
} DoubleWords;

int finite(double x) {
    DoubleWords v;
    u32 magnitude;
    u32 magnitudeMask;
    u32 bias;

    v.value = x;
    magnitude = v.words.high;
    magnitudeMask = 0x7FFFFFFFu;
    bias = -0x7FF00000u;
    magnitude &= magnitudeMask;
    return (magnitude + bias) >> 31;
}
