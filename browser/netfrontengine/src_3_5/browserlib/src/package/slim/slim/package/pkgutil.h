/*
	pkgutil.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /SpinningWheel/package/slim/slim/package/pkgutil.h 20    06/07/10 17:00 Siu $ */

#ifndef SLIM_PACKAGE_UTIL_H
#define SLIM_PACKAGE_UTIL_H

SLIM_BEGIN_C_LINKAGE

#define SLIM_PKGUTIL_SPLTEL_ALLOW_NONASCII 0x00000001

typedef struct TObjectParamItem_ TObjectParamItem;
struct TObjectParamItem_ {
	/* these are offset of fStringTable */
	slim_int fName;
	slim_int fValue;
	slim_int fValueType;
	slim_pix fOutlinePix; /* for TBrowser_PaneElmeentAttrValToStringByOutline */
};

typedef struct TObjectParams_ TObjectParams;
struct TObjectParams_ {
	TExpandingBuf fStringTable;
	slim_int fStringTableOff;
	slim_int fLength;
	TObjectParamItem fItem[1];
};

#define TObjectParams_GetLength(self) ((self)->fLength)
#define TObjectParams_GetOutlinePix(self, i) ((self)->fItem[(i)].fOutlinePix)
enum {
	SLIM_OBJPARA_SETGET_NAME,
	SLIM_OBJPARA_SETGET_VALUE,
	SLIM_OBJPARA_SETGET_VALUETYPE
};
#define TObjectParams_GetName(self,i) TObjectParams_GetX((self),(i),SLIM_OBJPARA_SETGET_NAME)
#define TObjectParams_GetValue(self,i) TObjectParams_GetX((self),(i),SLIM_OBJPARA_SETGET_VALUE)
#define TObjectParams_GetValueType(self,i) TObjectParams_GetX((self),(i),SLIM_OBJPARA_SETGET_VALUETYPE)
SLIM_API slim_char * TObjectParams_GetX(TObjectParams *self, slim_int in_idx, slim_int in_which);
SLIM_API slim_int TObjectParams_GetIndex(TObjectParams *self, slim_char *in_name, slim_int in_len, slim_bool in_ignore_case);

#define TBrowser_PkgUtil_PaneGetObjectParams(self,pane,pix) TBrowserPane_PkgUtil_GetObjectParams((pane),(pix))
SLIM_API TObjectParams * TBrowserPane_PkgUtil_GetObjectParams(TBrowserPane *self, slim_pix in_pix);
SLIM_API void TObjectParams_Delete(TObjectParams *self);

slim_bool PkgUtil_SplitTelSchemeX(slim_split_ss *inout_ss, slim_int in_charset, slim_int in_flag);
#define PkgUtil_SplitTelScheme(ss, cs) PkgUtil_SplitTelSchemeX((ss),(cs),SLIM_FLAG_NONE)
#define PkgUtil_SplitTelSchemeAllowNonASCII(ss, cs) PkgUtil_SplitTelSchemeX((ss),(cs),SLIM_PKGUTIL_SPLTEL_ALLOW_NONASCII)

slim_int PkgUtil_CountTelNums(slim_char *in_s, slim_int in_len, slim_int in_charset);
slim_bool PkgUtil_CheckNonASCII(slim_char *in_s, slim_int in_len, slim_int in_charset);
TURLString PkgUtil_MakeAbsoluteURL(TBrowserPane *in_pane, slim_char *in_s, slim_int in_len);
slim_bool PkgUtil_IsAllASCII(slim_char *in_s, slim_int in_len, slim_int in_charset);

enum {
	SLIM_BRCOMMAND_QUERY_PKGUTIL_PRKEY_ENCRYPT = SLIM_BRCOMMAND_OEM + 1,
	SLIM_BRCOMMAND_PKGUTIL_END
};

typedef void (*PkgUtilPrKeyEncReplyProc)(slim_opaque in_instance, slim_byte *in_buf, slim_int in_len, slim_int in_result);

struct TBrowserCommand_PkgUtil_PrivateKeyEncrypt_ {
	/* private */
	slim_opaque fInstance;
	PkgUtilPrKeyEncReplyProc fReplyProc;

	/* public */
	slim_handle fPrKey;
	slim_int fPrKeyLen;
	slim_handle fBuf;
	slim_int fLen;
};
typedef struct TBrowserCommand_PkgUtil_PrivateKeyEncrypt_ TBrowserCommand_PkgUtil_PrivateKeyEncrypt;

struct TBrowserReply_PkgUtil_PrivateKeyEncrypt_ {
	slim_byte *fBuf;
	slim_int fLen;
	slim_int fResult;
};
typedef struct TBrowserReply_PkgUtil_PrivateKeyEncrypt_ TBrowserReply_PkgUtil_PrivateKeyEncrypt;

slim_bool PkgUtil_PrivateKeyEncrypt(slim_opaque in_instance, PkgUtilPrKeyEncReplyProc in_proc, 
									BrowserCommand_OEM_IsMatchedProc in_is_match_proc,
									slim_byte *in_key, slim_int in_key_len, 
									slim_byte *in_buf, slim_int in_len, slim_opaque in_aux);

slim_int PkgUtil_ReadHeaderDate(slim_char *in_s, slim_int in_len, slim_char *in_name, slim_int in_len_or_id, slim_date *out_date);

SLIM_END_C_LINKAGE

#endif
