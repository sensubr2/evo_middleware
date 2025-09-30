/*
	loom_jscontext.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_ERR_H
#define LOOM_JS_ERR_H

SLIM_BEGIN_C_LINKAGE

TJSObject JSErrorObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, slim_int in_type);

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_ERR_H */
