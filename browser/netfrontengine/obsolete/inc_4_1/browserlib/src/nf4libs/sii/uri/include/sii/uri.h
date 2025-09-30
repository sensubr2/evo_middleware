/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_URI_H
#define SII_URI_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif
#ifndef SII_STRING_H
#include <sii/string.h>
#endif
#ifndef SII_ENCODE_H
#include <sii/encode.h>
#endif

SII_BEGIN_C_LINKAGE

/*
#define SII_SII_CONFIG_FURISTRING_USE_IDN 
#define SII_SII_CONFIG_FURISTRING_USE_PATH_CHARSET
*/
#define SII_SII_CONFIG_FURISTRING_USE_QUERY_CHARSET

typedef struct FURIStringGlobal_ FURIStringGlobal;
typedef struct FURIStringSchemeInfo_ FURIStringSchemeInfo;
typedef struct FURIString_ FURIString;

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
    FURIStringSchemeInfo_SCHEME_ID_DATA, /* @todo data scheme is not yet implemented. */
    FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT,
    FURIStringSchemeInfo_SCHEME_ID_Enums
};

#define FURIStringSchemeInfo_COMPLETE_EMPTY_PATH    0x00000001

typedef sii_int (*FURIStringSchemeInfo_MakeNormalizedProc)(FURIStringSchemeInfo *self, sii_wchar *in_s, sii_offlen *in_offlen, sii_int in_charset, sii_wchar *out_t, sii_offlen *out_offlen, sii_int *out_len);
typedef FString *(*FURIStringSchemeInfo_MakeReadableProc)(FURIString *in_uri, sii_int *out_err);

struct FURIStringSchemeInfo_ {
    sii_wchar *fScheme; /* e.g. "http" */
    sii_int fSchemeLength;
    FURIStringSchemeInfo_SCHEME_ID fSchemeId;
    sii_wchar *fDefaultHost;
    sii_int fDefaultHostLength;
    sii_int fDefaultPort;
    sii_int fDefaultFlag;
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
    FURIString_COMPONENT_TYPE_OPAQUE,
    FURIString_COMPONENT_TYPE_Enums
};

struct FURIString_ {
    FURIStringGlobal *fGlobal;
    FURIStringSchemeInfo *fSchemeInfo;
    sii_int fLength;
    sii_offlen fComponentOffLen[FURIString_COMPONENT_TYPE_Enums];
    sii_int fCharset;
    sii_int fRefCount;
    sii_wchar fBuffer[1]; /* must be tail, because it's variable length */
};

FURIString *FURIString_MakeAbsSS(FURIString *in_uri_base, sii_wchar *in_s_rel, sii_int in_len_rel, sii_int in_charset, sii_int *out_err);
#define FURIString_NewSS(in_s, in_len, in_charset, out_err) FURIString_MakeAbsSS(sii_nil, (in_s), (in_len), (in_charset), (out_err))
#define FURIString_MakeAbsCS(in_uri_base, in_s_rel, in_charset, out_err) FURIString_MakeAbsSS((in_uri_base), (in_s_rel), sii_uc_strlen(in_s_rel), (in_charset), (out_err))
#define FURIString_NewCS(in_s, in_charset, out_err) FURIString_NewSS((in_s), sii_uc_strlen(in_s), (in_charset), (out_err))

FURIString *FURIString_MakeAbsSSA(FURIString *in_uri_base, sii_char *in_s_rel, sii_int in_len_rel, sii_int in_charset, sii_int *out_err);
#define FURIString_NewSSA(in_s, in_len, in_charset, out_err) FURIString_MakeAbsSSA(sii_nil, (in_s), (in_len), (in_charset), (out_err))
#define FURIString_MakeAbsCSA(in_uri_base, in_s_rel, in_charset, out_err) FURIString_MakeAbsSSA(in_uri_base, (in_s_rel), sii_ac_strlen(in_s_rel), (in_charset), (out_err))
#define FURIString_NewCSA(in_s, in_charset, out_err) FURIString_NewSSA((in_s), sii_ac_strlen(in_s), (in_charset), (out_err))

FURIString *FURIString_MakeFUS(FURIString *in_uri);
void FURIString_Delete(FURIString *self);

sii_bool FURIString_Equal(FURIString *self, FURIString *in_other);

sii_char *FURIString_MakeCSA(FURIString *self);
#define FURIString_MakeReadable(in_uri, out_err) ((in_uri)->fSchemeInfo->fMakeReadableProc((in_uri), (out_err)))

sii_wchar *FURIString_PeekBuffer(FURIString *self);
sii_int FURIString_Length(FURIString *self);

sii_int FURIString_GetPort(FURIString *self);

#define FURIString_GetSchemeId(self) ((self)->fSchemeInfo->fSchemeId)
#define FURIString_IsFileScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_FILE)
#define FURIString_IsHttpScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_HTTP)
#define FURIString_IsHttpsScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_HTTPS)
#define FURIString_IsDataScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_DATA)
#define FURIString_IsJavascriptScheme(self) (FURIString_GetSchemeId(self) == FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT)

SII_END_C_LINKAGE

#endif
