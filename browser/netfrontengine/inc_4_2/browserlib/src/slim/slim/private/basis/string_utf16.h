/*
	string_utf16.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_STRING_UTF16_H_PRIVATE
#define SLIM_STRING_UTF16_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_LOOM

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

/*
 * UTF16 String
 */
struct iTSharedStringUTF16_ {
	slim_int fRefCount;
	slim_int fLength;
	sii_wchar fString[1]; /* variable length */
};
typedef struct iTSharedStringUTF16_ iTSharedStringUTF16;
typedef struct iTSharedStringUTF16_ **TSharedStringUTF16;

TSharedStringUTF16 SharedStringUTF16_NewSS(sii_wchar *in_s, slim_int in_len);
TSharedStringUTF16 TSharedStringUTF16_Use(TSharedStringUTF16 self);
#define SharedStringUTF16_NewTS(ts) TSharedStringUTF16_Use(ts)
void TSharedStringUTF16_Delete(TSharedStringUTF16 self);
slim_int TSharedStringUTF16_Length(TSharedStringUTF16 self);
sii_wchar * TSharedStringUTF16_Lock(TSharedStringUTF16 self);
void TSharedStringUTF16_Unlock(TSharedStringUTF16 self);
sii_wchar * TSharedStringUTF16_Locate(TSharedStringUTF16 self);
void TSharedStringUTF16_Unlocate(TSharedStringUTF16 self);

#endif

SLIM_END_C_LINKAGE

#endif

