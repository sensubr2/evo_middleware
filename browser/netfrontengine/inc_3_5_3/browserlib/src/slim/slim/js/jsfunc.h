/*
	jsfunc.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSFUNC_H
#define SLIM_JSFUNC_H

SLIM_BEGIN_C_LINKAGE

/* Local Object (Activation Object) */


/*	Function Object type */

enum {
	JS_CODETYPE_GLOBAL,
	JS_CODETYPE_EVAL,
	JS_CODETYPE_FUNCTIONDECLARATION,
	JS_CODETYPE_FUNCTIONEXPRESSION,
	JS_CODETYPE_C,
	JS_CODETYPE_PSEUDO_GLOBAL,
	JS_CODETYPES
};

/* API */

#define TJSFunctionObject_Scope(classe,obj) TJSObject_Scope((classe),(obj))
#define iTJSObject_CheckUseHash(iobj) ((iobj)->fClass->fFinalize == TJSHashObject_Finalize)

SLIM_END_C_LINKAGE

#endif
