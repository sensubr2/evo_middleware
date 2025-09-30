/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/uri.h>
#include <sii/memory.h>
#include <sii/encode.h>
#include <sii/unicode.h>

SII_UT_TESTCASE(sii_nil) void
test_GetPort
(utFTestFixture *in_fixture)
{
    FURIString *uri;
    sii_int err;
    sii_bool ok;

    /* http://host/path */
    sii_wchar base_s1[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    /* http://host:80/path */
    sii_wchar base_s2[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x003a, 0x0038, 0x0030, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    /* http://host:81/path */
    sii_wchar base_s3[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x003a, 0x0038, 0x0031, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    /* http://host:65535/path */
    sii_wchar base_s4[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x003a, 0x0036, 0x0035, 0x0035, 0x0033, 0x0035, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    /* http://host:65536/path */
    sii_wchar base_s5[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x003a, 0x0036, 0x0035, 0x0035, 0x0033, 0x0036, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    /* http://host:2147483648/path */
    sii_wchar base_s6[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x003a, 0x0032, 0x0031, 0x0034, 0x0037, 0x0034, 0x0038, 0x0033, 0x0036, 0x0034, 0x0038, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    /* http://host:abc/path */
    sii_wchar base_s7[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x003a, 0x0061, 0x0062, 0x0063, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    /* http://host:/path */
    sii_wchar base_s8[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x003a, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    /* http://host:0080/path */
    sii_wchar base_s9[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x003a, 0x0030, 0x0030, 0x0038, 0x0030, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    /* http://host:%3080/path */
    sii_wchar base_s10[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x003a, 0x0025, 0x0033, 0x0030, 0x0038, 0x0030, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    ok = sii_package_all_initialize();
    SII_ASSERT(ok);

    uri = FURIString_NewCS(base_s1, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetPort(uri) == 80);
    FURIString_Delete(uri);

    uri = FURIString_NewCS(base_s2, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetPort(uri) == 80);
    FURIString_Delete(uri);

    uri = FURIString_NewCS(base_s3, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetPort(uri) == 81);
    FURIString_Delete(uri);

    uri = FURIString_NewCS(base_s4, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetPort(uri) == 65535);
    FURIString_Delete(uri);

    uri = FURIString_NewCS(base_s5, FCodec_CHARSET_UTF8, &err);
    SII_UT_ASSERT(err == SII_E_INVAL && uri == sii_nil);

    uri = FURIString_NewCS(base_s6, FCodec_CHARSET_UTF8, &err);
    SII_UT_ASSERT(err == SII_E_INVAL && uri == sii_nil);

    uri = FURIString_NewCS(base_s7, FCodec_CHARSET_UTF8, &err);
    SII_UT_ASSERT(err == SII_E_INVAL && uri == sii_nil);

    uri = FURIString_NewCS(base_s8, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetPort(uri) == 80);
    FURIString_Delete(uri);

    uri = FURIString_NewCS(base_s9, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetPort(uri) == 80);
    FURIString_Delete(uri);

    uri = FURIString_NewCS(base_s10, FCodec_CHARSET_UTF8, &err);
    SII_UT_ASSERT(err == SII_E_INVAL && uri == sii_nil);

    sii_package_all_finalize();
}
