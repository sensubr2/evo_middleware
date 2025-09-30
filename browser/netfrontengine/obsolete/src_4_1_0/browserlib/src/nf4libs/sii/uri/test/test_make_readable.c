/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/uri.h>
#include <sii/memory.h>
#include <sii/encode.h>

SII_UT_TESTCASE(sii_nil) void
test_MakeReadable
(utFTestFixture *in_fixture)
{
    FURIString *uri;
    FString *fs;
    sii_int err;
    sii_bool ok;

    /* http://host/path?query#fragment */
    sii_wchar ans[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x003f, 0x0071, 0x0075, 0x0065, 0x0072, 0x0079, 0x0023, 0x0066, 0x0072, 0x0061, 0x0067, 0x006d, 0x0065, 0x006e, 0x0074, 0x000a, 0x0000};

    ok = sii_package_all_initialize();
    SII_ASSERT(ok);

    uri = FURIString_NewCSA(SII_T("http://userinfo@host/path?query#fragment"), FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(err != SII_E_NOMEM);

    fs = FURIString_MakeReadable(uri, &err);
    FURIString_Delete(uri);
    SII_ASSERT(err != SII_E_NOMEM);
    SII_UT_ASSERT(err == SII_E_OK);
    SII_UT_ASSERT(0 == sii_uc_strncmp(ans, FString_GetBuffer(fs), FString_Length(fs)));
    FString_Delete(fs);

    sii_package_all_finalize();
}
