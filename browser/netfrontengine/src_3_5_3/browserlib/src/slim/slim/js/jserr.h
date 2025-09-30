/*
	jserr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSERR_H
#define SLIM_JSERR_H

SLIM_BEGIN_C_LINKAGE

enum {
	JS_ERR_ERROR,
	JS_ERR_EVALERROR,
	JS_ERR_RANGEERROR,
	JS_ERR_REFERENCEERROR,
	JS_ERR_SYNTAXERROR,
	JS_ERR_TYPEERROR,
	JS_ERR_URIERROR
};


#define JSUserErrorObject_New(thrd, context_object, state) (JSErrorObject_New((thrd), (context_object), (state), JS_ERR_ERROR))

SLIM_END_C_LINKAGE

#endif
