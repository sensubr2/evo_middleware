/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/uri.h>
#include <sii/memory.h>
#include <sii/encode.h>
#include <sii/unicode.h>
#include <sii/clib.h>

#define WCHAR_SIZE	100
sii_wchar wchar_literal[WCHAR_SIZE];
sii_wchar *
SII_URI_L(sii_char *in_char_literal)
{
    int i, len;

    if (in_char_literal == sii_nil) {
        len = 0;
    } else {
        len = sii_ac_strlen(in_char_literal);
    }
    SII_ASSERT(len < WCHAR_SIZE);
    for (i = 0; i < len; i++) {
        wchar_literal[i] = in_char_literal[i];
    }
    wchar_literal[len] = 0;

    return wchar_literal;
}

SII_UT_TESTCASE(sii_nil) void
test_ComponentManipulation
(utFTestFixture *in_fixture)
{
    sii_bool ok;
    sii_int len, err;
    FURIString *uri;

    ok = sii_package_all_initialize();
    SII_ASSERT(ok);

    uri = FURIString_NewCSA(SII_T("http://userinfo@host:8080/path?query#fragment"), FCodec_CHARSET_ASCII, &err);
    SII_ASSERT(err == SII_E_OK);
    len = FURIString_SchemeStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("http"))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("http")), FURIString_PeekSchemeStringBuffer(uri), len) == 0);
    len = FURIString_AuthorityStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("userinfo@host:8080"))) == FURIString_AuthorityStringLength(uri));
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("userinfo@host:8080")), FURIString_PeekAuthorityStringBuffer(uri), FURIString_AuthorityStringLength(uri)) == 0);
    len = FURIString_UserinfoStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("userinfo"))) == FURIString_UserinfoStringLength(uri));
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("userinfo")), FURIString_PeekUserinfoStringBuffer(uri), FURIString_UserinfoStringLength(uri)) == 0);
    len = FURIString_HostStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("host"))) == FURIString_HostStringLength(uri));
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("host")), FURIString_PeekHostStringBuffer(uri), FURIString_HostStringLength(uri)) == 0);
    len = FURIString_PortStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("8080"))) == FURIString_PortStringLength(uri));
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("8080")), FURIString_PeekPortStringBuffer(uri), FURIString_PortStringLength(uri)) == 0);
    len = FURIString_PathStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("/path"))) == FURIString_PathStringLength(uri));
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("/path")), FURIString_PeekPathStringBuffer(uri), FURIString_PathStringLength(uri)) == 0);
    len = FURIString_QueryStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("query"))) == FURIString_QueryStringLength(uri));
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("query")), FURIString_PeekQueryStringBuffer(uri), FURIString_QueryStringLength(uri)) == 0);
    len = FURIString_FragmentStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("fragment"))) == FURIString_FragmentStringLength(uri));
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("fragment")), FURIString_PeekFragmentStringBuffer(uri), FURIString_FragmentStringLength(uri)) == 0);
    FURIString_Delete(uri);

    uri = FURIString_NewCSA(SII_T("http://@host:?#"), FCodec_CHARSET_ASCII, &err);
    SII_ASSERT(err == SII_E_OK);
    len = FURIString_SchemeStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("http"))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("http")), FURIString_PeekSchemeStringBuffer(uri), len) == 0);
    len = FURIString_AuthorityStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("@host"))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("@host")), FURIString_PeekAuthorityStringBuffer(uri), len) == 0);
    len = FURIString_UserinfoStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len == 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T(""))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("")), FURIString_PeekUserinfoStringBuffer(uri), len) == 0);
    len = FURIString_HostStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("host"))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("host")), FURIString_PeekHostStringBuffer(uri), len) == 0);
    len = FURIString_PortStringLength(uri);
    SII_UT_ASSERT(len == FURIString_COMPONENT_UNDEFINED);
    len = FURIString_PathStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("/"))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("/")), FURIString_PeekPathStringBuffer(uri), len) == 0);
    len = FURIString_QueryStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len == 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T(""))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("")), FURIString_PeekQueryStringBuffer(uri), len) == 0);
    len = FURIString_FragmentStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len == 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T(""))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("")), FURIString_PeekFragmentStringBuffer(uri), len) == 0);
    FURIString_Delete(uri);

    uri = FURIString_NewCSA(SII_T("javascript:program"), FCodec_CHARSET_ASCII, &err);
    SII_ASSERT(err == SII_E_OK);
    len = FURIString_SchemeStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("javascript"))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("javascript")), FURIString_PeekSchemeStringBuffer(uri), len) == 0);
    len = FURIString_AuthorityStringLength(uri);
    SII_UT_ASSERT(len == FURIString_COMPONENT_UNDEFINED);
    len = FURIString_UserinfoStringLength(uri);
    SII_UT_ASSERT(len == FURIString_COMPONENT_UNDEFINED);
    len = FURIString_HostStringLength(uri);
    SII_UT_ASSERT(len == FURIString_COMPONENT_UNDEFINED);
    len = FURIString_PortStringLength(uri);
    SII_UT_ASSERT(len == FURIString_COMPONENT_UNDEFINED);
    len = FURIString_PathStringLength(uri);
    SII_UT_ASSERT(len != FURIString_COMPONENT_UNDEFINED && len != FURIString_COMPONENT_UNDEFINED && len != 0);
    SII_UT_ASSERT(sii_uc_strlen(SII_URI_L(SII_T("program"))) == len);
    SII_UT_ASSERT(sii_uc_strncmp(SII_URI_L(SII_T("program")), FURIString_PeekPathStringBuffer(uri), len) == 0);
    len = FURIString_QueryStringLength(uri);
    SII_UT_ASSERT(len == FURIString_COMPONENT_UNDEFINED);
    len = FURIString_FragmentStringLength(uri);
    SII_UT_ASSERT(len == FURIString_COMPONENT_UNDEFINED);
    FURIString_Delete(uri);

    sii_package_all_finalize();
}