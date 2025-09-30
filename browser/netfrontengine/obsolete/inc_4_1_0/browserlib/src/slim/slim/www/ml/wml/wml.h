/*
	wml.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_H
#define SLIM_WWW_WML_H

#include <slim/www/ml/wml/wmldecl.h>
#include <slim/www/ml/wml/wmlparse.h>

SLIM_BEGIN_C_LINKAGE

/* WML error */
enum {
	SLIM_WML_E_OK,
	SLIM_WML_E_GENERIC,
	SLIM_WML_E_ACCESS_DENIED,
	SLIM_WML_E_INVALID_VARREF,
	SLIM_WML_E_LOOP
};

/*
 * WMLContext
 */
typedef struct TWMLContext_ TWMLContext;

typedef struct TWMLContextClass_ TWMLContextClass;
struct TWMLContextClass_ {
	slim_int fMaxLoopCount;
};

/* API */
#define TBrowser_SetWMLLooseMode(self, flag) \
{\
	WMLParser_IgnoreUnknowns(&(self)->fWMLParserClass, flag);\
	WMLParser_OmitValidation(&(self)->fWMLParserClass, flag);\
	WMLParser_IgnoreGrammarError(&(self)->fWMLParserClass, flag);\
	WMLParser_PermitInvalidReference(&(self)->fWMLParserClass, flag);\
}

#define TBrowser_SetWMLMaxLoopCount(self, count) ((self)->fWMLContextClass.fMaxLoopCount = (count))
SLIM_END_C_LINKAGE

#include <slim/www/ml/wml/wmlpmake.h>
#include <slim/www/ml/wml/wmlcmd.h>
#endif

