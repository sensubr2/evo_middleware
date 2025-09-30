/*
	wdgtpref.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WDGTPREF_H_PRIVATE
#define SLIM_WDGTPREF_H_PRIVATE

#include <slim/libcore.h>
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/private/widget/bondisecuritymgr/bondisecuritymgr.h>
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

SLIM_BEGIN_C_LINKAGE

struct TWidgetPrefCookie_ {
	slim_int fType;
	slim_int fState;
	slim_int fRemain;
	slim_pix fSerializePix;
	slim_int fTotal;
	slim_int fKeyLen;
	slim_int fValueLen;
	slim_byte *fKey;
	slim_byte *fValue;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	TBONDIPromptStorageCookie fBONDIPromptCookie;
#endif
	slim_int fPreferenceType;
};
typedef struct TWidgetPrefCookie_ TWidgetPrefCookie;

enum {
	SLIM_WIDGET_PREF_COOKIE_TYPE_LOAD = 0,
	SLIM_WIDGET_PREF_COOKIE_TYPE_SAVE,
	SLIM_WIDGET_PREF_COOKIE_TYPES
};

typedef struct iTWidgetContent_ **TWidgetContent;
typedef struct iTWidgetPref_ **TWidgetPref;

enum {
	SLIM_WIDGET_PREF_TYPE_UNSPECIFIED = 0,
	SLIM_WIDGET_PREF_TYPE_NORMAL,
	SLIM_WIDGET_PREF_TYPE_W3C,
	SLIM_WIDGET_PREF_TYPE_W3C_MODIFIED,
	SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED
};

TWidgetPref WidgetPref_New(TWidgetContent in_widget_content, slim_opaque in_content_id, slim_int in_max_size);
void TWidgetPref_Delete(TWidgetPref self);
void TWidgetPref_SetDirty(TWidgetPref self, slim_bool in_dirty);
slim_int TWidgetPref_Set(TWidgetPref self, slim_char *in_key, slim_int in_key_len,
	slim_char *in_value, slim_int in_value_len, slim_int in_preference_type);
slim_int TWidgetPref_Get(TWidgetPref self, slim_char *in_key, slim_int in_len,
	slim_char **out_val, slim_int *out_val_len);
slim_int TWidgetPref_Remove(TWidgetPref self, slim_char *in_key, slim_int in_len);
slim_bool TWidgetPref_IsChanged(TWidgetPref self);
slim_int TWidgetPref_SerializedSize(TWidgetPref self);
void TWidgetPref_BeginSerialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie);
slim_int TWidgetPref_Serialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie,
	slim_char *out_buf, slim_int in_len, slim_int *out_len);
void TWidgetPref_EndSerialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie);
void TWidgetPref_BeginDeserialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie);
slim_int TWidgetPref_Deserialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie,
	slim_char *in_buf, slim_int in_len);
void TWidgetPref_EndDeserialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie);

SLIM_END_C_LINKAGE

#endif /* SLIM_WDGTPREF_H_PRIVATE */
