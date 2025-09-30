/*
	loom_jsutil.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_UTIL_H
#define LOOM_JS_UTIL_H

SLIM_BEGIN_C_LINKAGE

/* Util */
slim_int js_format_jstoken(slim_char *out_s, TJSToken *in_token); /* for debug */
slim_int js_format_jsvalue(slim_char *out_s, TJSValue *in_value); /* for debug */

/* Loom expansion */

sii_bool jsFCellFunctionProgressiveFX_Initialize(jsFCellFunctionProgressiveFX *self, jsFState *in_js, sii_wchar *in_name, sii_int in_name_len, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_len_prop, sii_opaque in_userdata);
jsFCellObject * jsFState_NewCellFunctionProgressiveFX(jsFState *self, sii_wchar *in_name, sii_int in_name_len, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_len_prop, sii_opaque in_userdata);
jsFCellObject * jsFState_NewCellFunctionProgressiveFXProto(jsFState *self);
sii_bool jsFCellFunctionProgressiveFXProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
sii_bool jsbFObject_AddNativeProgressiveMethodFX(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, jsFCellObject *in_proto, SII_ROM jsbFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_opaque in_userdata);
sii_bool jsbFObject_AddNativeProgressivePropertyFX(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_int in_flag, sii_opaque in_userdata);
sii_opaque jsFCellFunctionProgressiveFX_UserData(jsbFObject *self);
void jsFCellFunctionProgressiveFX_SetFrameUserDataDeleteProc(jsbFObject *self, jsframe_userdata_delete_proc in_proc);
void jsFCellFunctionProgressiveFX_InvokeFinalize(jsbFThread *in_thread, jsbFObject *self);
jsbFBindString* jsFCellFunctionProgressiveFX_AttrName(jsbFObject *self);

/* FrameUserDataObject */

struct jsFCellFrameUserDataObject_ {
    jsFCellObject b;
    slim_opaque fFrameUserData[JS_FRAME_USERDATA_NUM];
};
typedef struct jsFCellFrameUserDataObject_ jsFCellFrameUserDataObject;

jsFCellObject *jsFState_NewCellFrameUserDataObject(jsFState *self);
void jsFCellFrameUserDataObject_SetFrameUserData(jsbFObject *self, slim_int in_x, slim_opaque in_userdata);
slim_opaque jsFCellFrameUserDataObject_FrameUserData(jsbFObject *self, slim_int in_x);

sii_wchar *JSUtil_NewUTF16SSFromArchCharSetSS(slim_char *in_s, slim_int in_s_len, slim_int in_charset, sii_int *out_utf16_len);
void JSUtil_DeleteUTF16SS(sii_wchar *in_s);
sii_char *JSUtil_NewArchCharSetSSFromUTF16SS(sii_wchar *in_s, sii_int in_s_len, slim_int in_charset, sii_int *out_arch_charset_len);
sii_char *JSUtil_NewArchCharSetSSFromUTF16FS(jsbFBindString *in_fcs, slim_int in_charset, sii_int *out_arch_charset_len);
void JSUtil_DeleteArchCharSetSS(sii_char *in_s);
jsbFBindString* JSUtil_NewBindStringFromArchCharSetSS(TJSThread in_thrd, slim_char *in_s, slim_int in_s_len);

slim_int js_format_jsfvalue(TJSThread in_engine, slim_char *out_s, jsFValue *in_value);

jsFState_EError JSUtil_ConvertObjectToPrimitiveString(TJSThread in_thrd, jsFCellObject *in_obj, jsFValue *out_val);

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_UTIL_H */
