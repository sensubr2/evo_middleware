/*
	loom_jsfunc.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_FUNC_H
#define LOOM_JS_FUNC_H

SLIM_BEGIN_C_LINKAGE

/* TJSCCodeObject */
TJSObject JSCCodeObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSObject in_proto, slim_opaque in_scope, TJSCCodeInfo *in_ccode_info, slim_opaque in_data); /* in_gen: JS_OBJ_PERMANENT */
slim_opaque TJSCCodeObject_PreCheckData(TJSClass *in_class, TJSObject in_function);
void TJSCCodeObject_SetPreCheckData(TJSClass *in_class, TJSObject in_function, slim_opaque in_data);

/* TJSFunctionObject */
TJSObject JSFunctionObject_NewSS(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, slim_opaque in_scope, slim_char *in_args_s, slim_int in_args_len, slim_char *in_s, slim_int in_l, slim_int in_line, slim_int in_codetype, slim_int in_func_flag);

TJSObject TJSCCodeObject_ContextObject(TJSClass *in_class, TJSObject self);

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_FUNC_H */
