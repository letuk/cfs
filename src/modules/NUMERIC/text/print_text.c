#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "module/linkage.h"

#define TEXT_LIMIT 1024

// Original: NUMERIC.DLL 0x20a24d30
// FUNCTION: NUMERIC 0x20a24d30
static int WriteDigits(char* text, unsigned value, int limit, unsigned radix, int uppercase)
{
    int count = 0;

    // The digits are written least significant first.
    uppercase = uppercase ? 'A' - '9' - 1 : 'a' - '9' - 1;

    if (limit > 0) {
        do {
            unsigned digit = value % radix;
            value /= radix;
            digit += '0';
            if (digit > '9')
                digit += uppercase;
            *text++ = (char)digit;
            ++count;
        } while (count < limit && value);
    }
    return count;
}

// Original: NUMERIC.DLL 0x20a24da0
// FUNCTION: NUMERIC 0x20a24da0
static void ReverseText(char* first, char* last)
{
    while (last > first) {
        char ch = *first;
        *first++ = *last;
        *last-- = ch;
    }
}

// Original: NUMERIC.DLL 0x20a24dc0
// FUNCTION: NUMERIC 0x20a24dc0
static const char* ReadNumber(const char* format, int* number)
{
    int value = 0;
    while (*format >= '0' && *format <= '9')
        value = value * 10 + *format++ - '0';
    *number = value;
    return format;
}

// Each write can jump straight to the retail termination path at 0x20a25533.
// The caller must allow for a terminator after all 1024 output characters.
#define PUT(ch) do { \
    if (!remaining) goto done; \
    *out++ = (ch); \
    --remaining; \
} while (0)

// Original: NUMERIC.DLL 0x20a24df0
// FUNCTION: NUMERIC 0x20a24df0
static int PrintTextV(char* text, const char* format, va_list args)
{
    int count;
    va_list ap;
    int negative;
    union {
        unsigned value;
        char narrow[2];
        wchar_t wide[2];
    } item;
    int left;
    int precision;
    char* buffer;
    int decimal;
    int shortForm;
    char* start;
    char* out = text;
    int remaining = TEXT_LIMIT;

    char ch;
    ap = args;
    ch = *format;

    while (ch) {
        char pad;
        char prefix;
        int width, length, uppercase;
        unsigned radix;
        const char* source;
        const wchar_t* wide;
        int converted;

        switch (ch) {
        case '%':
            left = 0;
            prefix = 0;
            ++format;
            while (*format) {
                if (*format == '-')
                    ++left;
                else if (*format == '#')
                    ++prefix;
                else
                    break;
                ++format;
            }
            if (*format == '0') {
                pad = '0';
                ++format;
            } else {
                pad = ' ';
            }
            format = ReadNumber(format, &count);
            width = count;
            if (*format == '.') {
                format = ReadNumber(format + 1, &count);
                precision = count;
            } else {
                precision = -1;
            }

            length = 0;
            shortForm = 0;
            if (*format == 'w') {
                ++format;
                length = 2;
            } else if (*format == 'l') {
                ++format;
                length = 1;
            } else if (*format == 't') {
                ++format;
            } else if (*format == 'h') {
                ++format;
                shortForm = 1;
            }
            uppercase = 0;
            radix = 10;
            negative = 0;
            ch = *format;
            switch (ch) {
            case 'd':
            case 'i':
                length = 1;
                negative = 1;
                // Fall through to the decimal conversion.
            case 'u':
                prefix = 0;
                goto integer;

            case 'X':
                uppercase = 1;
                goto hexadecimal;
            case 'x':
hexadecimal:
                // Uppercase and lowercase hexadecimal share 0x20a24f42.
                radix = 16;
                if (prefix) {
                    if (uppercase)
                        prefix = 'X';
                    else
                        prefix = 'x';
                }
integer:
                // The retail decimal cases join the hexadecimal cases at 0x20a24f5d.
                if (left || precision >= 0)
                    pad = ' ';
                if (!length && negative)
                    item.value = va_arg(ap, short);
                else
                    item.value = va_arg(ap, unsigned);
                if (negative && (int)item.value < 0)
                    item.value = -(int)item.value;
                else
                    negative = 0;

                // Build the field backwards, including the sign and prefix.
                start = out;
                count = WriteDigits(out, item.value, remaining, radix, uppercase);
                remaining -= count;
                if (!remaining)
                    goto done;
                out += count;
                length = precision - count;
                width -= count;
                if (length > 0)
                    width -= length;
                while (length-- > 0)
                    PUT('0');

                if (width > 0 && !left) {
                    if (pad != '0') {
                        if (negative) {
                            negative = 0;
                            PUT('-');
                            --width;
                        }
                        // Retail excludes the hex prefix from the field width.
                        if (prefix) {
                            PUT(prefix);
                            PUT('0');
                            prefix = 0;
                        }
                    }
                    if (negative)
                        --width;
                    while (width-- > 0)
                        PUT(pad);
                    if (negative)
                        PUT('-');
                    if (prefix) {
                        PUT(prefix);
                        PUT('0');
                    }
                    ReverseText(start, out - 1);
                } else {
                    if (negative) {
                        PUT('-');
                        --width;
                    }
                    if (prefix) {
                        PUT(prefix);
                        PUT('0');
                    }
                    ReverseText(start, out - 1);
                    while (width-- > 0)
                        PUT(pad);
                }
                break;

            case 'f':
                source = _fcvt(va_arg(ap, double), precision == -1 ? 6 : precision,
                               &decimal, &negative);
                count = strlen(source);
                decimal = max(0, decimal);
                width -= count + (precision != 0);
                if (width > 0 && !left) {
                    if (pad == '0' && negative) {
                        negative = 0;
                        PUT('-');
                        --width;
                    }
                    if (negative)
                        --width;
                    while (width-- > 0)
                        PUT(pad);
                }
                if (negative) {
                    PUT('-');
                    if (left)
                        --width;
                }
                // Retail inserts a point only before a digit returned by _fcvt.
                for (length = 0; length < count; ) {
                    if (length == decimal)
                        PUT('.');
                    ++length;
                    PUT(*source++);
                }
                while (width-- > 0)
                    PUT(pad);
                break;

            case 'C':
                if (!length && !shortForm)
                    length = 1;
                // Fall through to the character conversion.
            case 'c':
                count = 1;
                if (length) {
                    item.wide[1] = 0;
                    item.wide[0] = va_arg(ap, wchar_t);
                    wide = item.wide;
                    goto convert;
                }
                item.narrow[1] = 0;
                item.narrow[0] = va_arg(ap, char);
                source = item.narrow;
                goto narrow;

            case 'S':
                if (!length && !shortForm)
                    length = 1;
                // Fall through to the string conversion.
            case 's':
                if (length) {
                    wide = va_arg(ap, const wchar_t*);
                    if (!wide)
                        count = 0;
                    else
                        count = wcslen(wide);
convert:
                    // Wide characters and strings share the conversion at 0x20a2530e.
                    count = wcstombs(NULL, wide, 0);
                    ImportTable.api.link->memory_alloc(1, count + 1, (void**)&buffer, 0);
                    count = wcstombs(buffer, wide, count + 1);
                    source = buffer;
                    converted = count;
                } else {
                    source = va_arg(ap, const char*);
                    if (!source)
                        count = 0;
                    else
                        count = strlen(source);
narrow:
                    // Narrow characters join narrow strings at 0x20a25380.
                    converted = 0;
                }
                if (precision >= 0 && count > precision)
                    count = precision;
                width -= count;
                if (converted && max(0, width) + count >= remaining)
                    goto freeBuffer;
                if (left) {
                    while (count--)
                        PUT(*source++);
                    while (width-- > 0)
                        PUT(pad);
                } else {
                    while (width-- > 0)
                        PUT(pad);
                    while (count--)
                        PUT(*source++);
                }
                if (converted)
                    ImportTable.api.link->memory_free((void**)&buffer);
                break;

            case 0:
                goto done;
            default:
                goto literal;
            }
            break;

        case '$': {
            // $<number>A and $*A take a value pointer for the simulator formatter.
            int number = 0;
            ++format;
            if (*format == '*') {
                number = va_arg(ap, int);
                ++format;
            } else {
                while (*format >= '0' && *format <= '9')
                    number = number * 10 + *format++ - '0';
            }
            ch = *format;
            if (ch == 'A') {
                source = FormatValue(va_arg(ap, const void*), number, NULL);
                count = strlen(source);
                while (count--)
                    PUT(*source++);
                break;
            }
            // Fall through for an unrecognized simulator conversion.
        }
        default:
literal:
            // Unknown conversions and ordinary characters share 0x20a254f5.
            PUT(ch);
        }
        ++format;
        ch = *format;
    }
    *out = 0;
    return TEXT_LIMIT - remaining;

freeBuffer:
    // An oversized wide field stops formatting after releasing its buffer.
    ImportTable.api.link->memory_free((void**)&buffer);
done:
    *out = 0;
    return TEXT_LIMIT - remaining;
}

// Original: NUMERIC.DLL 0x20a25600
// FUNCTION: NUMERIC 0x20a25600
int __cdecl PrintText(char* text, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    return PrintTextV(text, format, args);
}
