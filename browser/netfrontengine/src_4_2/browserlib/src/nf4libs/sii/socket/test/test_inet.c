/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/inet.h>
#include <sii/clib.h>
#include <sii/string.h>

static void
test_inet_ac_pton_v4(sii_char *in_s, sii_bool in_success, sii_byte *in_addr)
{
    sii_bool success;
    sii_ip_addr addr;

    success = sii_inet_ac_pton(SII_IP_ADDR_TYPE_V4, in_s, sii_ac_strlen(in_s), &addr);
    if (success != in_success) {
        SII_UT_ERROR(in_s);
    }
    SII_UT_ASSERT(success == in_success);
    if (success) {
        SII_UT_ASSERT(addr.fType == SII_IP_ADDR_TYPE_V4);
        SII_UT_ASSERT(sii_memcmp(addr.fAddr, in_addr, sii_sizeof(sii_byte) * 4) == 0);
    }
}

static void
test_inet_ac_pton_v6(sii_char *in_s, sii_bool in_success, sii_byte *in_addr)
{
    sii_bool success;
    sii_ip_addr addr;

    success = sii_inet_ac_pton(SII_IP_ADDR_TYPE_V6, in_s, sii_ac_strlen(in_s), &addr);
    if (success != in_success) {
        SII_UT_ERROR(in_s);
    }
    SII_UT_ASSERT(success == in_success);
    if (success) {
        SII_UT_ASSERT(addr.fType == SII_IP_ADDR_TYPE_V6);
        SII_UT_ASSERT(sii_memcmp(addr.fAddr, in_addr, sii_sizeof(sii_byte) * 16) == 0);
    }
}

static void
test_inet_uc_pton_v4(sii_char *in_s, sii_bool in_success, sii_byte *in_addr)
{
    FString *str;
    sii_bool success;
    sii_ip_addr addr;

    str = FString_NewCSA(in_s);
    SII_ASSERT(str);

    success = sii_inet_uc_pton(SII_IP_ADDR_TYPE_V4, FString_GetBuffer(str), FString_Length(str), &addr);
    if (success != in_success) {
        SII_UT_ERROR(in_s);
    }
    SII_UT_ASSERT(success == in_success);
    if (success) {
        SII_UT_ASSERT(addr.fType == SII_IP_ADDR_TYPE_V4);
        SII_UT_ASSERT(sii_memcmp(addr.fAddr, in_addr, sii_sizeof(sii_byte) * 4) == 0);
    }

    FString_Delete(str);
}

static void
test_inet_uc_pton_v6(sii_char *in_s, sii_bool in_success, sii_byte *in_addr)
{
    FString *str;
    sii_bool success;
    sii_ip_addr addr;

    str = FString_NewCSA(in_s);
    SII_ASSERT(str);

    success = sii_inet_uc_pton(SII_IP_ADDR_TYPE_V6, FString_GetBuffer(str), FString_Length(str), &addr);
    if (success != in_success) {
        SII_UT_ERROR(in_s);
    }
    SII_UT_ASSERT(success == in_success);
    if (success) {
        SII_UT_ASSERT(addr.fType == SII_IP_ADDR_TYPE_V6);
        SII_UT_ASSERT(sii_memcmp(addr.fAddr, in_addr, sii_sizeof(sii_byte) * 16) == 0);
    }

    FString_Delete(str);
}

struct FPtonV4TestData_ {
    sii_char *fStr;
    sii_bool fSuccess;
    sii_byte fAddr[4];
};
typedef struct FPtonV4TestData_ FPtonV4TestData;

static FPtonV4TestData v4test[] = {
    {SII_T("0.0.0.0"), sii_true, {0,0,0,0}},
    {SII_T("255.255.255.255"), sii_true, {255,255,255,255}},

    {SII_T("256.0.0.0"), sii_false, {0,0,0,0}},
    {SII_T("0.256.0.0"), sii_false, {0,0,0,0}},
    {SII_T("0.0.256.0"), sii_false, {0,0,0,0}},
    {SII_T("0.0.0.256"), sii_false, {0,0,0,0}},

    {SII_T("1A.0.0.0"), sii_false, {0,0,0,0}},
    {SII_T("0.1A.0.0"), sii_false, {0,0,0,0}},
    {SII_T("0.0.1A.0"), sii_false, {0,0,0,0}},
    {SII_T("0.0.0.1A"), sii_false, {0,0,0,0}},

    {SII_T("1.1.1.1.1"), sii_false, {0,0,0,0}},
    {SII_T("1.1.1"), sii_false, {0,0,0,0}},

    {SII_T("1"), sii_false, {0,0,0,0}},
    {SII_T(".1.1.1.1"), sii_false, {0,0,0,0}},
    {SII_T("1..1.1.1"), sii_false, {0,0,0,0}},
    {SII_T("1.1..1.1"), sii_false, {0,0,0,0}},
    {SII_T("1.1.1..1"), sii_false, {0,0,0,0}},
    {SII_T("1.1.1.1."), sii_false, {0,0,0,0}},
};

struct FPtonV6TestData_ {
    sii_char *fStr;
    sii_bool fSuccess;
    sii_byte fAddr[16];
};
typedef struct FPtonV6TestData_ FPtonV6TestData;

static FPtonV6TestData rfc2373_example[] = {
    {SII_T("FEDC:BA98:7654:3210:FEDC:BA98:7654:3210"), sii_true, {0xFE,0xDC,0xBA,0x98,0x76,0x54,0x32,0x10,0xFE,0xDC,0xBA,0x98,0x76,0x54,0x32,0x10}},
    {SII_T("1080:0:0:0:8:800:200C:417A"), sii_true, {0x10,0x80,0,0,0,0,0,0,0,0x8,0x8,0x0,0x20,0x0C,0x41,0x7A}},
    {SII_T("FF01:0:0:0:0:0:0:101"), sii_true, {0xFF,0x01,0,0,0,0,0,0,0,0,0,0,0,0,0x01,0x01}},
    {SII_T("0:0:0:0:0:0:0:1"), sii_true, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1}},
    {SII_T("0:0:0:0:0:0:0:0"), sii_true, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("1080::8:800:200C:417A"), sii_true, {0x10,0x80,0,0,0,0,0,0,0,0x8,0x8,0x0,0x20,0x0C,0x41,0x7A}},
    {SII_T("FF01::101"),  sii_true, {0xFF,0x01,0,0,0,0,0,0,0,0,0,0,0,0,0x01,0x01}},
    {SII_T("::1"),  sii_true, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1}},
    {SII_T("::"),  sii_true, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("0:0:0:0:0:0:13.1.68.3"),  sii_true, {0,0,0,0,0,0,0,0,0,0,0,0,13,1,68,3}},
    {SII_T("0:0:0:0:0:FFFF:129.144.52.38"),  sii_true, {0,0,0,0,0,0,0,0,0,0,0xFF,0xFF,129,144,52,38}},
    {SII_T("::13.1.68.3"),  sii_true, {0,0,0,0,0,0,0,0,0,0,0,0,13,1,68,3}},
    {SII_T("::FFFF:129.144.52.38"),  sii_true, {0,0,0,0,0,0,0,0,0,0,0xFF,0xFF,129,144,52,38}},
};

static FPtonV6TestData v6test[] = {
    {SII_T("10000:0:0:0:0:0:0:0"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("0:0:0:0:10000:0:0:0"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("0:0:0:0:0:0:0:10000"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},

    {SII_T("FFFG:0:0:0:0:0:0:0"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("0:0:0:0:FFFG:0:0:0"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("0:0:0:0:0:0:0:FFFG"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},

    {SII_T("1:1:1:1:1:1:1:1:1"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("1:1:1:1:1:1:1"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},

    {SII_T("1111"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T(":1:1:1:1:1:1:1:1"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("1:1:1:1:1:1:1:1:"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},

    {SII_T("::"),  sii_true, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("::AAF1"), sii_true, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0xAA,0xF1}},
    {SII_T("AAF1::303"), sii_true, {0xAA,0xF1,0,0,0,0,0,0,0,0,0,0,0,0,0x03,0x03}},
    {SII_T("AAF1::"), sii_true, {0xAA,0xF1,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},

    {SII_T("::0:0:0:0:0:0:AAF1"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("AAF1:0:0:0::0:0:303"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("AAF1:0:0:0:0:0:0::"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},

    {SII_T("AAF1::CCDD::303"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},

    {SII_T(":::"),  sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T(":::AAF1"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("AAF1:::303"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("AAF1:::"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},

    {SII_T("FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:13.1.68.3"),  sii_true, {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,13,1,68,3}},
    {SII_T("FFFF:FFFF:FFFF:13.1.68.3:FFFF:FFFF:FFFF"),  sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("13.1.68.3:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF"),  sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
    {SII_T("AAAA:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:13.1.68.3"), sii_false, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}},
};

SII_UT_TESTCASE(sii_nil) void
test_inet_ac_pton_0001(utFTestFixture *in_fixture)
{
    sii_int i;

    sii_package_all_initialize();

    for (i = 0; i < SII_ARRAYSIZE(v4test); i++) {
        test_inet_ac_pton_v4(v4test[i].fStr, v4test[i].fSuccess, v4test[i].fAddr);
    }

    for (i = 0; i < SII_ARRAYSIZE(rfc2373_example); i++) {
        test_inet_ac_pton_v6(rfc2373_example[i].fStr, rfc2373_example[i].fSuccess, rfc2373_example[i].fAddr);
    }

    for (i = 0; i < SII_ARRAYSIZE(v6test); i++) {
        test_inet_ac_pton_v6(v6test[i].fStr, v6test[i].fSuccess, v6test[i].fAddr);
    }

    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_inet_uc_pton_0001(utFTestFixture *in_fixture)
{
    sii_int i;

    sii_package_all_initialize();

    for (i = 0; i < SII_ARRAYSIZE(v4test); i++) {
        test_inet_uc_pton_v4(v4test[i].fStr, v4test[i].fSuccess, v4test[i].fAddr);
    }

    for (i = 0; i < SII_ARRAYSIZE(rfc2373_example); i++) {
        test_inet_uc_pton_v6(rfc2373_example[i].fStr, rfc2373_example[i].fSuccess, rfc2373_example[i].fAddr);
    }

    for (i = 0; i < SII_ARRAYSIZE(v6test); i++) {
        test_inet_uc_pton_v6(v6test[i].fStr, v6test[i].fSuccess, v6test[i].fAddr);
    }

    sii_package_all_finalize();
}
