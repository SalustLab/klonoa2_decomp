/* Independent reconstruction from SLUS_201.51, 0x003297E0..0x0032A0FF.
 * The 16-byte-aligned switch table at 0x3F5BC0 follows the printf
 * strings and double literals at 0x3F5B90..0x3F5BBF. */
#include <types.h>
#include <stdarg.h>

extern void (*_putchar)(int);
extern void kprintf(const char *fmt, ...);
extern void deci2Putchar(int c);

s64 ftoi(u64 bits) {
    s64 result;
    s64 exponent = (bits << 1) >> 53;

    exponent -= 1075;

    if (exponent < -53) {
        return 0;
    }
    if (exponent > 12) {
        return 9999;
    }
    bits = (bits << 12) >> 12;
    bits |= (1ULL << 52);
    if (exponent < 0) {
        exponent = -exponent;
        /* DSRLV at 0x32983C uses the low six count bits. As with
         * itof below, a count outside 0..63 relies on the EE here. */
        bits >>= exponent - 2;
        if ((bits & 3) == 3) {
            bits = (bits >> 2) + 1;
        } else {
            bits >>= 2;
        }
        result = bits << 32;
    } else {
        bits <<= exponent;
        result = bits << 32;
    }
    /* Sign-extend the low word in the 64-bit result register. */
    return result >> 32;
}

double itof(s64 value) {
    s64 shift = 0;
    u64 sign = 0;
    s64 magnitude;
    s64 adjusted;

    if (!value) {
        return 0.0;
    }
    magnitude = value;
    if (value < 0) {
        magnitude = -(u64)value;
        sign = 1ULL << 63;
    }
    while (magnitude != 1) {
        shift++;
        magnitude >>= 1;
    }
    adjusted = shift + 1023;
    /* DSLLV at 0x3298E8 uses the low six bits of the count. At
     * magnitude one this depends on EE shift semantics (64 acts as 0). */
    if (shift < 53) {
        value = (u64)value << (64 - shift);
        value >>= 12;
    }
    return sign | (adjusted << 52) | value;
}

/* _printf handles zero before calling this decimal scaling loop. */
void printfloat(double value) {
    int exponent = 0;
    s64 digits;

    if (value < 0.0) {
        value = 0.0 - value;
        _putchar('-');
    }
    if (value < 0.1) {
        while (value < 0.1) {
            value *= 10.0;
            exponent--;
        }
    } else if (value >= 1.0) {
        while (value >= 1.0) {
            value /= 10.0;
            exponent++;
        }
    }
    /* 0x329A3C converts the product to u64 before ftoi. The signed
     * result occupies a full argument slot, whose low word feeds %d. */
    digits = ftoi(value * 1000000.0);
    kprintf("0.%d", digits);
    if (exponent >= 0) {
        kprintf("e+%d", exponent);
    } else {
        kprintf("e%d", exponent);
    }
}

/* The retail formatter reads the low part of each 8-byte argument
 * slot, including a single float at 0x329F00 and a byte at 0x329FF0.
 * Its %s path emits "(null)" for an empty string. */
void _printf(const char *fmt, va_list args) {
    char buffer[32];
    char *ptr;
    char *padding;
    int modifier;
    int width;
    int nextDigit;
    s64 number;
    u64 positive;
    float value;

    for (; *fmt; fmt++) {
        padding = 0;
        modifier = 0;
        if (*fmt == '%') {
nextSpecifier:
            fmt++;
            switch (*fmt) {
            case '0':
                width = fmt[1] - '0';
                nextDigit = fmt[2];
                if ((u8)width < 10) {
                    if ((u32)(nextDigit - '0') < 10) {
                        width = width * 10 + (nextDigit - '0');
                        if (width > 31) {
                            width = 31;
                        }
                        fmt += 2;
                    } else {
                        fmt++;
                    }
                    padding = &buffer[31 - width];
                    while (width > 0) {
                        buffer[31 - width] = '0';
                        width--;
                    }
                }
                goto nextSpecifier;

            case 'l':
                modifier = 'l';
                goto nextSpecifier;

            case 'h':
                modifier = 'h';
                goto nextSpecifier;

            case 'o':
                if (modifier == 'l') {
                    positive = va_arg(args, u64);
                } else if (modifier == 'h') {
                    positive = va_arg(args, u16);
                } else {
                    positive = va_arg(args, u32);
                }
                ptr = &buffer[31];
                *ptr = 0;
                if (!positive) {
                    *--ptr = '0';
                } else {
                    while (positive) {
                        *--ptr = '0' + (positive & 7);
                        positive >>= 3;
                    }
                }
                if (padding && padding < ptr) {
                    ptr = padding;
                }
                while (*ptr) {
                    _putchar(*ptr++);
                }
                break;

            case 'x':
                if (modifier == 'l') {
                    positive = va_arg(args, u64);
                } else if (modifier == 'h') {
                    positive = va_arg(args, u16);
                } else {
                    positive = va_arg(args, u32);
                }
                ptr = &buffer[31];
                *ptr = 0;
                if (!positive) {
                    *--ptr = '0';
                } else {
                    while (positive) {
                        u64 digit = positive & 15;

                        if (digit < 10) {
                            *--ptr = '0' + digit;
                        } else {
                            *--ptr = 'a' + digit - 10;
                        }
                        positive >>= 4;
                    }
                }
                if (padding && padding < ptr) {
                    ptr = padding;
                }
                while (*ptr) {
                    _putchar(*ptr++);
                }
                break;

            case 'd':
                if (modifier == 'l') {
                    number = va_arg(args, s64);
                } else if (modifier == 'h') {
                    number = va_arg(args, s16);
                } else {
                    number = va_arg(args, s32);
                }
                ptr = &buffer[31];
                *ptr = 0;
                if (!number) {
                    *--ptr = '0';
                } else {
                    if (number < 0) {
                        number = -(u64)number;
                        _putchar('-');
                    }
                    while (number) {
                        *--ptr = '0' + number % 10;
                        number /= 10;
                    }
                }
                if (padding && padding < ptr) {
                    ptr = padding;
                }
                while (*ptr) {
                    _putchar(*ptr++);
                }
                break;

            case 'u':
                if (modifier == 'l') {
                    positive = va_arg(args, u64);
                } else if (modifier == 'h') {
                    positive = va_arg(args, u16);
                } else {
                    positive = va_arg(args, u32);
                }
                ptr = &buffer[31];
                *ptr = 0;
                if (!positive) {
                    *--ptr = '0';
                } else {
                    while (positive) {
                        *--ptr = '0' + positive % 10;
                        positive /= 10;
                    }
                }
                if (padding && padding < ptr) {
                    ptr = padding;
                }
                while (*ptr) {
                    _putchar(*ptr++);
                }
                break;

            case 'e':
            case 'f':
                value = va_arg(args, float);
                if (value == 0.0f) {
                    _putchar('0');
                } else {
                    printfloat(value);
                }
                break;

            case 's': {
                char *str = va_arg(args, char *);

                if (!*str) {
                    _putchar('(');
                    _putchar('n');
                    _putchar('u');
                    _putchar('l');
                    _putchar('l');
                    _putchar(')');
                } else {
                    ptr = str;
                    while (*ptr) {
                        _putchar(*ptr);
                        ptr++;
                    }
                }
                break;
            }

            case 'c':
                number = va_arg(args, char);
                _putchar(number);
                break;
            }
        } else {
            _putchar(*fmt);
        }
    }
}

void kprintf(const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    _printf(fmt, args);
    va_end(args);
}

void scePrintf(const char *fmt, ...) {
    void (*old)(int) = _putchar;
    va_list args;

    _putchar = deci2Putchar;
    va_start(args, fmt);
    _printf(fmt, args);
    va_end(args);
    _putchar = old;
}
