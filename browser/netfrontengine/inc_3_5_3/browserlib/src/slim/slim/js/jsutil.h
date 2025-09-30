/*
	jsutil.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSUTIL_H
#define SLIM_JSUTIL_H

#include <slim/js/jslex.h>
#include <slim/js/jsparse.h>
#include <slim/js/jstoken.h>

SLIM_BEGIN_C_LINKAGE

/* ID array */

struct TJSIDList_ {
	TJSOpaqueCompoList fBase;
};

/* TJSFunctionList */

struct TJSFunctionList_ {
	TJSOpaqueCompoList fBase;
};

/* stack structure */

struct TJSSpecStack_ {
	TSpecStack fBase;
};
typedef struct TJSSpecStack_ TJSSpecStack;

SLIM_END_C_LINKAGE

#endif /* SLIM_JSUTIL_H */
