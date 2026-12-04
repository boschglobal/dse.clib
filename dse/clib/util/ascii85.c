// Copyright 2025 Robert Bosch GmbH
//
// SPDX-License-Identifier: Apache-2.0

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>


/**
 *  dse_ascii85_encode
 *
 *  Encode a binary string with ASCII85 encoding (to a null-terminated string).
 *  The encoded string is unframed and contains no whitespace.
 *
 *  Parameters
 *  ----------
 *  source : const char*
 *      The binary string to be encoded.
 *
 *  source_len : size_t
 *      The length of the binary source string.
 *
 *  Returns
 *  -------
 *      char* : ASCII85 encoded string. Caller to free.
 */
char* dse_ascii85_encode(const char* source, size_t source_len)
{
    if (source == NULL) {
        errno = EINVAL;
        return NULL;
    }

    /* Reserve five characters per group, plus the string terminator. */
    size_t groups = source_len / 4 + (source_len % 4 != 0);
    if (groups > (UINT32_MAX - 1) / 5) {
        errno = EOVERFLOW;
        return NULL;
    }

    char* result = malloc(groups * 5 + 1);
    if (result == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    /* Encode complete groups directly, without copying through a temporary
     * buffer. Each group is interpreted as a big-endian 32-bit value. */
    char* out = result;
    while (source_len >= 4) {
        uint32_t value = (uint32_t)(uint8_t)source[0] << 24 |
                         (uint32_t)(uint8_t)source[1] << 16 |
                         (uint32_t)(uint8_t)source[2] << 8 |
                         (uint32_t)(uint8_t)source[3];
        source += 4;
        source_len -= 4;

        /* Only a complete group of four zero bytes can be shortened to 'z'. */
        if (value == 0) {
            *out++ = 'z';
            continue;
        }
        /* Convert the value to five base-85 digits in the range '!' to 'u'. */
        for (int i = 4; i >= 0; i--) {
            out[i] = (char)(value % 85 + '!');
            value /= 85;
        }
        out += 5;
    }

    /* A partial group is padded with zero bytes, but only its first n + 1
     * encoded digits are written. */
    if (source_len > 0) {
        uint32_t value = 0;
        for (size_t i = 0; i < source_len; i++) {
            value |= (uint32_t)(uint8_t)source[i] << (24 - i * 8);
        }
        char digits[5];
        for (int i = 4; i >= 0; i--) {
            digits[i] = (char)(value % 85 + '!');
            value /= 85;
        }
        memcpy(out, digits, source_len + 1);
        out += source_len + 1;
    }
    *out = '\0';
    return result;
}


static int ascii85_whitespace(unsigned char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}


static int decode_ascii85(
    const char* source, size_t source_len, char* output, size_t* length)
{
    size_t      count = 0;
    const char* end = source + source_len;
    while (*source != '\0') {
        /* Whitespace may occur between groups or within a group of digits. */
        while (ascii85_whitespace((unsigned char)*source))
            source++;
        if (*source == '\0') break;

        /* Decode complete groups without the per-character whitespace and
         * partial-group checks. Other input continues through the general path.
         */
        if ((size_t)(end - source) >= 5) {
            const unsigned char* p = (const unsigned char*)source;
            if (p[0] >= '!' && p[0] <= 'u' && p[1] >= '!' && p[1] <= 'u' &&
                p[2] >= '!' && p[2] <= 'u' && p[3] >= '!' && p[3] <= 'u' &&
                p[4] >= '!' && p[4] <= 'u') {
                uint64_t value = p[0] - '!';
                for (int i = 1; i < 5; i++)
                    value = value * 85 + (p[i] - '!');
                if (value > UINT32_MAX) {
                    errno = EINVAL;
                    return -1;
                }
                if (count > (size_t)UINT32_MAX - 1 - 4) {
                    errno = EOVERFLOW;
                    return -1;
                }
                output[count] = (char)(value >> 24);
                output[count + 1] = (char)(value >> 16);
                output[count + 2] = (char)(value >> 8);
                output[count + 3] = (char)value;
                count += 4;
                source += 5;
                continue;
            }
        }
        uint64_t value = 0;
        size_t   digits = 0;
        size_t   bytes;
        /* 'z' represents four zero bytes and is valid only between groups. */
        if (*source == 'z') {
            source++;
            bytes = 4;
        } else {
            /* Decode up to five digits, rejecting 'z' within a group. */
            while (digits < 5 && *source != '\0') {
                unsigned char c = (unsigned char)*source++;
                if (ascii85_whitespace(c)) continue;
                if (c < '!' || c > 'u') {
                    errno = EINVAL;
                    return -1;
                }
                value = value * 85 + (c - '!');
                digits++;
            }
            /* A final group needs at least two digits to represent a byte. */
            if (digits == 1) {
                errno = EINVAL;
                return -1;
            }
            /* Pad the final partial group with 'u', then discard its
             * corresponding extra bytes from the decoded value. */
            bytes = digits - 1;
            for (size_t i = digits; i < 5; i++)
                value = value * 85 + 84;
            /* A five-digit value must fit in four bytes. */
            if (value > UINT32_MAX) {
                errno = EINVAL;
                return -1;
            }
        }
        /* Keep the output and its terminating byte within the size limit. */
        if (count > (size_t)UINT32_MAX - 1 - bytes) {
            errno = EOVERFLOW;
            return -1;
        }
        /* Write the decoded bytes in big-endian order. */
        for (size_t i = 0; i < bytes; i++) {
            output[count + i] = (char)(value >> (24 - i * 8));
        }
        count += bytes;
    }
    *length = count;
    return 0;
}


/**
 *  dse_ascii85_decode
 *
 *  Decode an ASCII85 encoded string into a binary string (which may
 *  contain null characters). ASCII whitespace (space, tab, line feed,
 *  vertical tab, form feed, and carriage return) is ignored.
 *
 *  Parameters
 *  ----------
 *  source : const char*
 *
 *  len : size_t*
 *      Pointer which receives the length of the resultant binary string.
 *
 *  Returns
 *  -------
 *      char* : Binary string decoded from source. Caller to free.
 */
char* dse_ascii85_decode(const char* source, size_t* len)
{
    if (len == NULL) {
        errno = EINVAL;
        return NULL;
    }
    *len = 0;
    if (source == NULL) {
        errno = EINVAL;
        return NULL;
    }

    /* Each 'z' can produce four bytes; other characters produce at most four
     * bytes per five characters. Counting whitespace as data overestimates the
     * size, so conversion and validation only need a single pass. */
    size_t source_len = strlen(source);
    size_t z_count = 0;
    for (size_t i = 0; i < source_len; i++)
        z_count += source[i] == 'z';
    size_t other = source_len - z_count;
    size_t groups = other / 5 + (other % 5 != 0);
    size_t max_groups = (UINT32_MAX - 1) / 4;
    size_t capacity = (z_count > max_groups || groups > max_groups - z_count)
                          ? (size_t)UINT32_MAX - 1
                          : (groups + z_count) * 4;

    char* result = malloc(capacity + 1);
    if (result == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    size_t length = 0;
    if (decode_ascii85(source, source_len, result, &length) != 0) {
        free(result);
        return NULL;
    }
    result[length] = '\0';
    *len = length;
    return result;
}
