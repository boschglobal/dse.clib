// Copyright 2025 Robert Bosch GmbH
//
// SPDX-License-Identifier: Apache-2.0

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <dse/testing.h>


#define UNUSED(x)     ((void)x)
#define ARRAY_SIZE(x) (sizeof(x) / sizeof(x[0]))


extern char* dse_ascii85_encode(const char* source, size_t len);
extern char* dse_ascii85_decode(const char* source, size_t* len);

int test_ascii85_setup(void** state)
{
    UNUSED(state);
    return 0;
}


int test_ascii85_teardown(void** state)
{
    UNUSED(state);
    return 0;
}


typedef struct TC_EN {
    const char* base;
    const char* enc;
} TC_EN;

void test_ascii85__encode(void** state)
{
    UNUSED(state);

    TC_EN tc[] = {
        {
            .base = "Man is distinguished, not only by his reason, but by this "
                    "singular passion from other animals, which is a lust of "
                    "the mind, that by a perseverance of delight in the "
                    "continued and indefatigable generation of knowledge, "
                    "exceeds the short vehemence of any carnal pleasure.",
            .enc = "9jqo^BlbD-BleB1DJ+*+F(f,q/0JhKF<GL>Cj@.4Gp$d7F!,L7@<6@)/"
                   "0JDEF<G%<+EV:2F!,O<DJ+*.@<*K0@<6L(Df-\\0Ec5e;DffZ(EZee.Bl."
                   "9pF\"AGXBPCsi+DGm>@3BB/F*&OCAfu2/"
                   "AKYi(DIb:@FD,*)+C]U=@3BN#EcYf8ATD3s@q?d$AftVqCh[NqF<G:8+EV:"
                   ".+Cf>-FD5W8ARlolDIal(DId<j@<?3r@:F%a+D58'ATD4$Bl@l3De:,-"
                   "DJs`8ARoFb/0JMK@qB4^F!,R<AKZ&-DfTqBG%G>uD.RTpAKYo'+CT/"
                   "5+Cei#DII?(E,9)oF*2M7/c",
        },
        { .base = "Please encode this", .enc = ":i']OF(HJ*DI[TqAKZ).Bla" },
        { .base = "This is an encoded sentence 01234567",
            .enc = "<+oue+DGm>@;[3!DI[TqARlp)ASuU$DI[6#0JP==1c70M" },
        { .base = "This is an encoded sentence 01234567",
            .enc = "<+oue+DGm>@;[3!DI[TqARlp)ASuU$DI[6#0JP==1c70M" }
    };

    for (size_t i = 0; i < ARRAY_SIZE(tc); i++) {
        char* encoded = dse_ascii85_encode(tc[i].base, strlen(tc[i].base));
        assert_string_equal(encoded, tc[i].enc);
        free(encoded);
    }
}

void test_ascii85__decode(void** state)
{
    UNUSED(state);

    TC_EN tc[] = {
        {
            .enc = "9jqo^BlbD-BleB1DJ+*+F(f,q/0JhKF<GL>Cj@.4Gp$d7F!,L7@<6@)/"
                   "0JDEF<G%<+EV:2F!,O<DJ+*.@<*K0@<6L(Df-\\0Ec5e;DffZ(EZee.Bl."
                   "9pF\"AGXBPCsi+DGm>@3BB/F*&OCAfu2/"
                   "AKYi(DIb:@FD,*)+C]U=@3BN#EcYf8ATD3s@q?d$AftVqCh[NqF<G:8+EV:"
                   ".+Cf>-FD5W8ARlolDIal(DId<j@<?3r@:F%a+D58'ATD4$Bl@l3De:,-"
                   "DJs`8ARoFb/0JMK@qB4^F!,R<AKZ&-DfTqBG%G>uD.RTpAKYo'+CT/"
                   "5+Cei#DII?(E,9)oF*2M7/c",
            .base = "Man is distinguished, not only by his reason, but by this "
                    "singular passion from other animals, which is a lust of "
                    "the mind, that by a perseverance of delight in the "
                    "continued and indefatigable generation of knowledge, "
                    "exceeds the short vehemence of any carnal pleasure.",
        },
        { .base = "Please encode this", .enc = ":i']OF(HJ*DI[TqAKZ).Bla" },
        { .base = "This is an encoded sentence 01234567",
            .enc = "<+oue+DGm>@;[3!DI[TqARlp)ASuU$DI[6#0JP==1c70M" }
    };
    for (size_t i = 0; i < ARRAY_SIZE(tc); i++) {
        size_t dec_len = 0;
        char*  base = dse_ascii85_decode(tc[i].enc, &dec_len);
        assert_string_equal(base, tc[i].base);
        free(base);
    }
}


typedef struct TC_RT {
    const char data[1000];
    size_t     data_len;
} TC_RT;

void test_ascii85__roundtrip(void** state)
{
    UNUSED(state);

    TC_RT tc[] = {
        {.data = { 0xff, 0xff, 0xff, 0xff, }, .data_len = 4 },
        {.data = { 0x00, }, .data_len = 1 },
        {.data = { 0x00, 0x00, }, .data_len = 2 },
        {.data = { 0x00, 0x00, 0x00, }, .data_len = 3 },
        {.data = { 0x00, 0x00, 0x00, 0x00, }, .data_len = 4 },
        {.data = { 0x00, 0x00, 0x00, 0x00, 0x00 }, .data_len = 5 },
        {.data = {
            0x74, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
            0x53, 0x46, 0x52, 0x41, 0x9a, 0xff, 0xff, 0xff,
            0x04, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
            0x04, 0x00, 0x00, 0x00, 0xb2, 0xff, 0xff, 0xff,
            0x01, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
            0xcc, 0xff, 0xff, 0xff, 0xf2, 0x03, 0x00, 0x00,
            0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
            0x01, 0x02, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x00,
        }, .data_len = (16 * 4) },
        {.data = {
            0x52, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
            0x53, 0x50, 0x44, 0x55, 0xbc, 0xff, 0xff, 0xff,
            0x04, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
            0x04, 0x00, 0x00, 0x00, 0xdc, 0xff, 0xff, 0xff,
            0x2a, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00,
            0x22, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00,
            0x0c, 0x00, 0x00, 0x00, 0x48, 0x65, 0x6c, 0x6c,
            0x6f, 0x20, 0x57, 0x6f, 0x72, 0x6c, 0x64, 0x00,
            0x10, 0x00, 0x14, 0x00, 0x04, 0x00, 0x08, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x10, 0x00,
            0x06, 0x00, 0x08, 0x00, 0x04, 0x00,
        }, .data_len = 86 },
    };
    for (size_t i = 0; i < ARRAY_SIZE(tc); i++) {
        char*  enc_string = dse_ascii85_encode(tc[i].data, tc[i].data_len);
        size_t dec_len = 0;
        char*  dec_string = dse_ascii85_decode(enc_string, &dec_len);
        assert_int_equal(tc[i].data_len, dec_len);
        assert_memory_equal(tc[i].data, dec_string, dec_len);
        free(enc_string);
        free(dec_string);
    }
}

void test_ascii85__zero_groups(void** state)
{
    UNUSED(state);
    const char zeros[8] = { 0 };
    const struct {
        size_t      length;
        const char* expected;
    } cases[] = {
        { 0, "" },
        { 1, "!!" },
        { 3, "!!!!" },
        { 4, "z" },
        { 5, "z!!" },
        { 8, "zz" },
    };
    for (size_t i = 0; i < ARRAY_SIZE(cases); i++) {
        char* encoded = dse_ascii85_encode(zeros, cases[i].length);
        assert_non_null(encoded);
        assert_string_equal(encoded, cases[i].expected);
        free(encoded);
    }
    size_t len = 0;
    char*  decoded = dse_ascii85_decode("!!!!!z", &len);
    assert_non_null(decoded);
    assert_int_equal(len, sizeof(zeros));
    assert_memory_equal(decoded, zeros, len);
    free(decoded);
}

void test_ascii85__high_bit(void** state)
{
    UNUSED(state);
    const char data[] = { (char)0x80, (char)0xff, 0, 1 };
    char*      encoded = dse_ascii85_encode(data, sizeof(data));
    assert_non_null(encoded);
    assert_string_equal(encoded, "JH#TM");
    size_t len = 0;
    char*  decoded = dse_ascii85_decode(encoded, &len);
    assert_non_null(decoded);
    assert_int_equal(len, sizeof(data));
    assert_memory_equal(decoded, data, len);
    free(decoded);
    free(encoded);
}

void test_ascii85__invalid(void** state)
{
    UNUSED(state);
    const char* cases[] = { "!!!!z", "!z", "z!", "!", "uuuuu", "v!!!!",
        "!!!!!~", "!! \n z", "! \t" };
    for (size_t i = 0; i < ARRAY_SIZE(cases); i++) {
        size_t len = 123;
        errno = 0;
        char* decoded = dse_ascii85_decode(cases[i], &len);
        assert_null(decoded);
        assert_int_equal(len, 0);
        assert_int_equal(errno, EINVAL);
    }
    size_t len = 123;
    assert_null(dse_ascii85_decode(NULL, &len));
    assert_int_equal(len, 0);
    assert_int_equal(errno, EINVAL);
    assert_null(dse_ascii85_decode("", NULL));
    assert_int_equal(errno, EINVAL);
    assert_null(dse_ascii85_encode(NULL, 0));
    assert_int_equal(errno, EINVAL);
}

void test_ascii85__whitespace(void** state)
{
    UNUSED(state);
    const char* encoded = " \t87c\nUR\rD]i,\"Ebo7\v\f ";
    const char* expected = "Hello World";
    size_t      len = 0;
    char*       decoded = dse_ascii85_decode(encoded, &len);
    assert_non_null(decoded);
    assert_int_equal(len, strlen(expected));
    assert_memory_equal(decoded, expected, len);
    free(decoded);

    decoded = dse_ascii85_decode(" \tz\n \t!! \r", &len);
    const char zeros[5] = { 0 };
    assert_non_null(decoded);
    assert_int_equal(len, sizeof(zeros));
    assert_memory_equal(decoded, zeros, len);
    free(decoded);

    decoded = dse_ascii85_decode(" \t\n\r\v\f", &len);
    assert_non_null(decoded);
    assert_int_equal(len, 0);
    free(decoded);
}

void test_ascii85__zero_shorthand_capacity(void** state)
{
    UNUSED(state);
    const char* encoded = "zzzzzzzzzzzzzzzzzzzz  !!!!!\n z!!";
    char        expected[89] = { 0 };
    size_t      len = 0;
    char*       decoded = dse_ascii85_decode(encoded, &len);
    assert_non_null(decoded);
    assert_int_equal(len, sizeof(expected));
    assert_memory_equal(decoded, expected, len);
    assert_int_equal(decoded[len], '\0');
    free(decoded);
}

void test_ascii85__full_group_fast_path(void** state)
{
    UNUSED(state);
    const char* encoded = "87cURD]i,\"z87c\nURD]i,\"Ebo7";
    const char  expected[] = { 'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 0, 0, 0,
         0, 'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd' };
    size_t      len = 0;
    char*       decoded = dse_ascii85_decode(encoded, &len);
    assert_non_null(decoded);
    assert_int_equal(len, sizeof(expected));
    assert_memory_equal(decoded, expected, len);
    free(decoded);

    decoded = dse_ascii85_decode("87cURuuuuu", &len);
    assert_null(decoded);
    assert_int_equal(len, 0);
    assert_int_equal(errno, EINVAL);

    const char max_value[] = { (char)0xff, (char)0xff, (char)0xff, (char)0xff };
    decoded = dse_ascii85_decode("s8W-!", &len);
    assert_non_null(decoded);
    assert_int_equal(len, sizeof(max_value));
    assert_memory_equal(decoded, max_value, len);
    free(decoded);
}

void test_ascii85__limits(void** state)
{
    UNUSED(state);
    errno = 0;
    assert_null(dse_ascii85_encode("", SIZE_MAX));
    assert_int_equal(errno, EOVERFLOW);
}


int run_ascii85_tests(void)
{
    void* s = test_ascii85_setup;
    void* t = test_ascii85_teardown;

    const struct CMUnitTest tests[] = {
        cmocka_unit_test_setup_teardown(test_ascii85__encode, s, t),
        cmocka_unit_test_setup_teardown(test_ascii85__decode, s, t),
        cmocka_unit_test_setup_teardown(test_ascii85__roundtrip, s, t),
        cmocka_unit_test_setup_teardown(test_ascii85__zero_groups, s, t),
        cmocka_unit_test_setup_teardown(test_ascii85__high_bit, s, t),
        cmocka_unit_test_setup_teardown(test_ascii85__invalid, s, t),
        cmocka_unit_test_setup_teardown(test_ascii85__whitespace, s, t),
        cmocka_unit_test_setup_teardown(
            test_ascii85__zero_shorthand_capacity, s, t),
        cmocka_unit_test_setup_teardown(
            test_ascii85__full_group_fast_path, s, t),
        cmocka_unit_test_setup_teardown(test_ascii85__limits, s, t),
    };

    return cmocka_run_group_tests_name("ASCII85", tests, NULL, NULL);
}
