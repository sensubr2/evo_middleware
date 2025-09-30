/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2008 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/uri.h>
#include <sii/memory.h>
#include <sii/encode.h>
#include <sii/unicode.h>

SII_UT_TESTCASE(sii_nil) void
test_scheme_id
(utFTestFixture *in_fixture)
{
    FURIString *uri;
    sii_bool ok;
    sii_int err;

    /* http://host/path */
    sii_wchar s_http[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};
    /* https://host/path */
    sii_wchar s_https[] = {0x0068, 0x0074, 0x0074, 0x0070, 0x0073, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};
    /* file:///path */
    sii_wchar s_file[] = {0x0066, 0x0069, 0x006c, 0x0065, 0x003a, 0x002f, 0x002f, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};
    /* data:mediatype */
    sii_wchar s_data[] = {0x0064, 0x0061, 0x0074, 0x0061, 0x003a, 0x006d, 0x0065, 0x0064, 0x0069, 0x0061, 0x0074, 0x0079, 0x0070, 0x0065, 0x0000};
    /* javascript:expression */
    sii_wchar s_javascript[] = {0x006a, 0x0061, 0x0076, 0x0061, 0x0073, 0x0063, 0x0072, 0x0069, 0x0070, 0x0074, 0x003a, 0x0065, 0x0078, 0x0070, 0x0072, 0x0065, 0x0073, 0x0073, 0x0069, 0x006f, 0x006e, 0x000a, 0x0000};
    /* unknown://host/path */
    sii_wchar s_unknown[] = {0x0075, 0x006e, 0x006b, 0x006e, 0x006f, 0x0077, 0x006e, 0x003a, 0x002f, 0x002f, 0x0068, 0x006f, 0x0073, 0x0074, 0x002f, 0x0070, 0x0061, 0x0074, 0x0068, 0x0000};

    ok = sii_package_all_initialize();
    SII_ASSERT(ok);

    uri = FURIString_NewCS(s_http, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(uri != sii_nil && err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetSchemeId(uri) == FURIStringSchemeInfo_SCHEME_ID_HTTP && FURIString_IsHttpScheme(uri));
    FURIString_Delete(uri);

    uri = FURIString_NewCS(s_https, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(uri != sii_nil && err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetSchemeId(uri) == FURIStringSchemeInfo_SCHEME_ID_HTTPS && FURIString_IsHttpsScheme(uri));
    FURIString_Delete(uri);

    uri = FURIString_NewCS(s_file, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(uri != sii_nil && err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetSchemeId(uri) == FURIStringSchemeInfo_SCHEME_ID_FILE && FURIString_IsFileScheme(uri));
    FURIString_Delete(uri);

    uri = FURIString_NewCS(s_data, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(uri != sii_nil && err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetSchemeId(uri) == FURIStringSchemeInfo_SCHEME_ID_DATA && FURIString_IsDataScheme(uri));
    FURIString_Delete(uri);

    uri = FURIString_NewCS(s_javascript, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(uri != sii_nil && err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetSchemeId(uri) == FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT && FURIString_IsJavascriptScheme(uri));
    FURIString_Delete(uri);

    uri = FURIString_NewCS(s_unknown, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(uri != sii_nil && err == SII_E_OK);
    SII_UT_ASSERT(FURIString_GetSchemeId(uri) == -1 && !FURIString_IsHttpScheme(uri) && !FURIString_IsHttpsScheme(uri) && !FURIString_IsFileScheme(uri));
    FURIString_Delete(uri);

    sii_package_all_finalize();
}
