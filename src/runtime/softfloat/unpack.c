/* EE software floating point. The unpackers at 0x31AB58 and 0x31BF88
 * collapse every exponent-zero input to signed zero. The single precision
 * test at 0x31BFD8 uses bit 20 of the fraction. The double precision
 * test at 0x31ABA8 uses bit 51. */
enum NumberClass { SIGNALLING_NAN, QUIET_NAN, ZERO, FINITE, INFINITY };

/* Pass local values. The special cases finish without adding a hidden
 * bit or writing the unbiased exponent. */
#define UNPACK_PARTS(out, exp, frac, max_exp, bias, guards, quiet, hidden) \
    do {                                                                   \
        if (!(exp)) {                                                      \
            (out)->kind = ZERO;                                            \
            break;                                                         \
        }                                                                  \
        if ((exp) == (max_exp)) {                                          \
            if (!(frac)) {                                                 \
                (out)->kind = INFINITY;                                    \
            } else {                                                       \
                if ((frac) & (quiet)) {                                    \
                    (out)->kind = QUIET_NAN;                               \
                } else {                                                   \
                    (out)->kind = SIGNALLING_NAN;                          \
                }                                                          \
                (out)->fraction = (frac);                                  \
            }                                                              \
            break;                                                         \
        }                                                                  \
        (out)->exponent = (exp) - (bias);                                  \
        (out)->kind = FINITE;                                              \
        (out)->fraction = ((frac) << (guards)) | (hidden);                 \
    } while (0)

typedef struct {
    enum NumberClass kind;
    unsigned int sign;
    int exponent;
    unsigned long long fraction;
} DoubleParts;

typedef struct {
    unsigned long long fraction : 52;
    unsigned int exponent : 11;
    unsigned int sign : 1;
} DoubleBits;

void __unpack_d(const DoubleBits *value, DoubleParts *out) {
    unsigned long long fraction = value->fraction;
    int exponent = value->exponent;

    out->sign = value->sign;
    UNPACK_PARTS(out, exponent, fraction, 2047, 1023, 8,
                 0x8000000000000ULL, 0x1000000000000000ULL);
}

typedef struct {
    enum NumberClass kind;
    unsigned int sign;
    int exponent;
    unsigned int fraction;
} FloatParts;

typedef struct {
    unsigned int fraction : 23;
    unsigned int exponent : 8;
    unsigned int sign : 1;
} FloatBits;

void __unpack_f(const FloatBits *value, FloatParts *out) {
    unsigned int fraction = value->fraction;
    int exponent = value->exponent;

    out->sign = value->sign;
    UNPACK_PARTS(out, exponent, fraction, 255, 127, 7, 0x100000, 0x40000000);
}
