/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_URI_H
#define SII_URI_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_URI_BASE_H
#include <sii/uri_base.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif
#ifndef SII_CLIB_H
#include <sii/clib.h>
#endif
#ifndef SII_UNICODE_H
#include <sii/unicode.h>
#endif
#ifndef SII_ENCODE_H
#include <sii/encode.h>
#endif

SII_BEGIN_C_LINKAGE

/*                  */
/* FURIStringGlobal */
/*                  */

struct FURIStringGlobal_ {
    FVarBag fVarBag;
    FList fSchemeInfoList;
    FBag fURIStringBag;
};

/*                      */
/* FURIStringSchemeInfo */
/*                      */

sii_enum(FURIStringSchemeInfo_SCHEME_ID) {
    FURIStringSchemeInfo_SCHEME_ID_UNKNOWN = -1,
    FURIStringSchemeInfo_SCHEME_ID_FILE = 0,
    FURIStringSchemeInfo_SCHEME_ID_HTTP,
    FURIStringSchemeInfo_SCHEME_ID_HTTPS,
    FURIStringSchemeInfo_SCHEME_ID_DATA,
    FURIStringSchemeInfo_SCHEME_ID_ABOUT,
    FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT,
    FURIStringSchemeInfo_SCHEME_ID_Enums
};

#define FURIStringSchemeInfo_HIERARCHICAL 0x0001
#define PORT_MAX 65535

typedef void (*FURIStringSchemeInfo_SplitProc)(sii_wchar *in_s, sii_int in_len, sii_uc_split_ss out_ss[]);
typedef sii_int (*FURIStringSchemeInfo_MakeNormalizedProc)(FURIStringSchemeInfo *self, sii_uc_split_ss in_ss[], sii_int in_charset, sii_ac_split_ss out_ss[]);
typedef sii_wchar *(*FURIStringSchemeInfo_MakeReadableProc)(FURIString *in_uri, sii_int *out_err);

struct FURIStringSchemeInfo_ {
    sii_wchar *fScheme; /* e.g. "http" */
    sii_int fSchemeLength;
    FURIStringSchemeInfo_SCHEME_ID fSchemeId;
    sii_wchar *fDefaultHost;
    sii_int fDefaultHostLength;
    sii_int fDefaultPort;
    sii_int fFlag;
    FURIStringSchemeInfo_SplitProc fSplitProc;
    FURIStringSchemeInfo_MakeNormalizedProc fMakeNormalizedProc;
    FURIStringSchemeInfo_MakeReadableProc fMakeReadableProc;
};

/*            */
/* FURIString */
/*            */

sii_enum(FURIString_COMPONENT_TYPE) {
    FURIString_COMPONENT_TYPE_SCHEME = 0,
    FURIString_COMPONENT_TYPE_AUTHORITY,
    FURIString_COMPONENT_TYPE_USERINFO,
    FURIString_COMPONENT_TYPE_HOST,
    FURIString_COMPONENT_TYPE_PORT,
    FURIString_COMPONENT_TYPE_PATH,
    FURIString_COMPONENT_TYPE_QUERY,
    FURIString_COMPONENT_TYPE_FRAGMENT,
    FURIString_COMPONENT_TYPE_Enums
};

struct FURIString_ {
    FURIStringSchemeInfo *fSchemeInfo;
    sii_int fLength;
    sii_uc_split_ss fComponentSS[FURIString_COMPONENT_TYPE_Enums]; /* @todo [TBD] Declare fComponentSS as sii_ac_split_ss. */
    sii_int fRefCount;
    sii_wchar fBuffer[1]; /* must be tail, because it's variable length */
};

/* constructor */
FURIString *FURIString_MakeAbsSS(FURIString *in_uri_base, sii_wchar *in_s_rel, sii_int in_len_rel, sii_int in_charset, sii_int *out_err);
#define FURIString_NewSS(in_s, in_len, in_charset, out_err) FURIString_MakeAbsSS(sii_nil, (in_s), (in_len), (in_charset), (out_err))
#define FURIString_MakeAbsCS(in_uri_base, in_s_rel, in_charset, out_err) FURIString_MakeAbsSS((in_uri_base), (in_s_rel), sii_uc_strlen(in_s_rel), (in_charset), (out_err))
#define FURIString_NewCS(in_s, in_charset, out_err) FURIString_NewSS((in_s), sii_uc_strlen(in_s), (in_charset), (out_err))

FURIString *FURIString_MakeAbsSSA(FURIString *in_uri_base, sii_char *in_s_rel, sii_int in_len_rel, sii_int in_charset, sii_int *out_err);
#define FURIString_NewSSA(in_s, in_len, in_charset, out_err) FURIString_MakeAbsSSA(sii_nil, (in_s), (in_len), (in_charset), (out_err))
#define FURIString_MakeAbsCSA(in_uri_base, in_s_rel, in_charset, out_err) FURIString_MakeAbsSSA(in_uri_base, (in_s_rel), sii_ac_strlen(in_s_rel), (in_charset), (out_err))
#define FURIString_NewCSA(in_s, in_charset, out_err) FURIString_NewSSA((in_s), sii_ac_strlen(in_s), (in_charset), (out_err))

void FURIString_Delete(FURIString *self);

/* getter/setter */
#define FURIString_GetSchemeId_(self) ((self)->fSchemeInfo->fSchemeId)

#define FURIString_PeekBuffer_(self) ((self)->fBuffer)
#define FURIString_PeekSchemeStringBuffer_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_SCHEME].s)
#define FURIString_PeekAuthorityStringBuffer_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_AUTHORITY].s)
#define FURIString_PeekUserinfoStringBuffer_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_USERINFO].s)
#define FURIString_PeekHostStringBuffer_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_HOST].s)
#define FURIString_PeekPortStringBuffer_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_PORT].s)
#define FURIString_PeekPathStringBuffer_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_PATH].s)
#define FURIString_PeekQueryStringBuffer_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_QUERY].s)
#define FURIString_PeekFragmentStringBuffer_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_FRAGMENT].s)
#define FURIString_Length_(self) ((self)->fLength)
#define FURIString_SchemeStringLength_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_SCHEME].chars)
#define FURIString_AuthorityStringLength_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_AUTHORITY].chars)
#define FURIString_UserinfoStringLength_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_USERINFO].chars)
#define FURIString_HostStringLength_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_HOST].chars)
#define FURIString_PortStringLength_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_PORT].chars)
#define FURIString_PathStringLength_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_PATH].chars)
#define FURIString_QueryStringLength_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_QUERY].chars)
#define FURIString_FragmentStringLength_(self) ((self)->fComponentSS[FURIString_COMPONENT_TYPE_FRAGMENT].chars)
#ifdef SII_CONFIG_DEBUG
sii_int FURIString_GetSchemeId(FURIString *self);

sii_wchar *FURIString_PeekBuffer(FURIString *self);
sii_wchar *FURIString_PeekSchemeStringBuffer(FURIString *self);
sii_wchar *FURIString_PeekAuthorityStringBuffer(FURIString *self);
sii_wchar *FURIString_PeekUserinfoStringBuffer(FURIString *self);
sii_wchar *FURIString_PeekHostStringBuffer(FURIString *self);
sii_wchar *FURIString_PeekPortStringBuffer(FURIString *self);
sii_wchar *FURIString_PeekPathStringBuffer(FURIString *self);
sii_wchar *FURIString_PeekQueryStringBuffer(FURIString *self);
sii_wchar *FURIString_PeekFragmentStringBuffer(FURIString *self);
sii_int FURIString_Length(FURIString *self);
sii_int FURIString_SchemeStringLength(FURIString *self);
sii_int FURIString_AuthorityStringLength(FURIString *self);
sii_int FURIString_UserinfoStringLength(FURIString *self);
sii_int FURIString_HostStringLength(FURIString *self);
sii_int FURIString_PortStringLength(FURIString *self);
sii_int FURIString_PathStringLength(FURIString *self);
sii_int FURIString_QueryStringLength(FURIString *self);
sii_int FURIString_FragmentStringLength(FURIString *self);
#else
#define FURIString_GetSchemeId(self) FURIString_GetSchemeId_(self)

#define FURIString_PeekBuffer(self) FURIString_PeekBuffer_(self)
#define FURIString_PeekSchemeStringBuffer(self) FURIString_PeekSchemeStringBuffer_(self)
#define FURIString_PeekAuthorityStringBuffer(self) FURIString_PeekAuthorityStringBuffer_(self)
#define FURIString_PeekUserinfoStringBuffer(self) FURIString_PeekUserinfoStringBuffer_(self)
#define FURIString_PeekHostStringBuffer(self) FURIString_PeekHostStringBuffer_(self)
#define FURIString_PeekPortStringBuffer(self) FURIString_PeekPortStringBuffer_(self)
#define FURIString_PeekPathStringBuffer(self) FURIString_PeekPathStringBuffer_(self)
#define FURIString_PeekQueryStringBuffer(self) FURIString_PeekQueryStringBuffer_(self)
#define FURIString_PeekFragmentStringBuffer(self) FURIString_PeekFragmentStringBuffer_(self)
#define FURIString_Length(self) FURIString_Length_(self)
#define FURIString_SchemeStringLength(self) FURIString_SchemeStringLength_(self)
#define FURIString_AuthorityStringLength(self) FURIString_AuthorityStringLength_(self)
#define FURIString_UserinfoStringLength(self) FURIString_UserinfoStringLength_(self)
#define FURIString_HostStringLength(self) FURIString_HostStringLength_(self)
#define FURIString_PortStringLength(self) FURIString_PortStringLength_(self)
#define FURIString_PathStringLength(self) FURIString_PathStringLength_(self)
#define FURIString_QueryStringLength(self) FURIString_QueryStringLength_(self)
#define FURIString_FragmentStringLength(self) FURIString_FragmentStringLength_(self)
#endif

sii_int FURIString_GetPort(FURIString *self);

/* util */
#define FURIString_COMPONENT_UNDEFINED -1

#define FURIString_IsFileScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_FILE)
#define FURIString_IsHttpScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_HTTP)
#define FURIString_IsHttpsScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_HTTPS)
#define FURIString_IsDataScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_DATA)
#define FURIString_IsAboutScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_ABOUT)
#define FURIString_IsJavascriptScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT)

#define FURIString_Equal_(self, in_other) (((self) == (in_other)) || sii_uc_ss_streq_ss((self)->fBuffer, (self)->fLength, (in_other)->fBuffer, (in_other)->fLength))
#ifdef SII_CONFIG_DEBUG
sii_bool FURIString_Equal(FURIString *self, FURIString *in_other);
#else
#define FURIString_Equal(self, in_other) FURIString_Equal_(self, in_other)
#endif
#define FURIString_EQUAL_TYPE_NOFRAGMENT 0x0001
sii_bool FURIString_EqualComponent(FURIString *self, FURIString *in_other, sii_int in_flag);

sii_char *FURIString_MakeCSA(FURIString *self);
FURIString *FURIString_MakeFUS(FURIString *in_uri);
FURIString *FURIString_MakeFUSForFormSubmission(FURIString *self, sii_char *in_s, sii_int in_len);
sii_int FURIString_MakeSourceString(FURIString *in_uri, sii_wchar **out_s, sii_int *out_len);
#define FURIString_MakeReadable(in_uri, out_err) ((in_uri)->fSchemeInfo->fMakeReadableProc((in_uri), (out_err)))

SII_END_C_LINKAGE

#endif
/* newline added for ST20 toolchain compatibility */

