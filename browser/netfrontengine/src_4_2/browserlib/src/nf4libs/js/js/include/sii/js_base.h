/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_JS_BASE_H
#define SII_JS_BASE_H

/* js basic type declaration and function prototype for IDL */

SII_BEGIN_C_LINKAGE

typedef double sii_double;

/* {{{ forward type declarations */
typedef struct jsFProgram_ jsFProgram;
typedef struct jsFSyntaxToken_ jsFSyntaxToken;
typedef struct jsFCell_ jsFCell;
typedef struct jsFCellString_ jsFCellString;
typedef struct jsFCellString_vtbl_ jsFCellString_vtbl;
typedef struct jsFCellLambda_ jsFCellLambda;
typedef struct jsFCellObject_ jsFCellObject;
typedef struct jsFCellFunctionLambda_ jsFCellFunctionLambda;
typedef struct jsFCellBooleanObject_ jsFCellBooleanObject;
typedef struct jsFCellDateObject_ jsFCellDateObject;
typedef struct jsFCellNumberObject_ jsFCellNumberObject;
typedef struct jsFCellStringObject_ jsFCellStringObject;
typedef struct jsFCellRegExpObject_ jsFCellRegExpObject;
typedef struct jsFCellArrayObject_ jsFCellArrayObject;
typedef struct jsFCellArgument_ jsFCellArgument;
typedef struct jsFState_ jsFState;
typedef struct jsFObjectClass_ jsFObjectClass;
typedef struct jsFCodeGen_ jsFCodeGen;
typedef struct jsFCodeGenHandler_ jsFCodeGenHandler;
typedef struct jsFCodeGenFrame_ jsFCodeGenFrame;
typedef struct jsFGlobalState_ jsFGlobalState;
typedef struct jsFExecContext_ jsFExecContext;
typedef struct jsFOwnPropertyRef_ jsFOwnPropertyRef;
typedef struct jsFPropertyRef_ jsFPropertyRef;
typedef struct jsFPropertyInlineCacheEntry_ jsFPropertyInlineCacheEntry;
typedef struct jsFCellFunction_ jsFCellFunction;
typedef struct jsFCellNumberDouble_ jsFCellNumberDouble;
typedef struct jsFCellObjectPropEnum_ jsFCellObjectPropEnum;
typedef struct jsFCellSubStringArray_ jsFCellSubStringArray;
typedef struct jsFCellJSONParser_ jsFCellJSONParser;
typedef struct jsFCellJSONStringifier_ jsFCellJSONStringifier;
typedef struct jsFCellGetterSetter_ jsFCellGetterSetter;
typedef struct jsFLayoutInfo_ jsFLayoutInfo;
typedef struct jsFLayoutInfoBag_ jsFLayoutInfoBag;
typedef struct jsFCodeBuffer_ jsFCodeBuffer;
/* check if this is needed in win32, because it is existing in js.h already
 * #ifdef _WIN32
 * typedef struct jsFCodeWord_ jsFCodeWord;
 * typedef struct jsFGlobalVarRefCode_ jsFGlobalVarRefCode;
 * #endif ** _WIN32 **
 */
typedef struct jsFSyntaxNode_ jsFSyntaxNode;
typedef struct jsFSyntaxTree_ jsFSyntaxTree;
typedef struct jsFParser_ jsFParser;
typedef struct jsFScopeChain_ jsFScopeChain;
/* }}} */

sii_enum (jsFState_EError) {
    jsFState_E_OK,
    jsFState_E_EXCEPTION,
    jsFState_E_POLL_CONTINUE,
    jsFState_E_SYNTAX,
    jsFState_E_FATAL
};

sii_enum (jsFExecContext_EType) {
    jsFExecContext_TYPE_PROGRAM,
    jsFExecContext_TYPE_FUNCTION,
    jsFExecContext_TYPE_NEW,
    jsFExecContext_TYPE_EVAL,
    jsFExecContext_NTYPES
};

sii_enum (jsFPropertyRef_EError) {
    jsFPropertyRef_E_FATAL      = 0,    /* this must be zero */
    jsFPropertyRef_E_FOUND,
    jsFPropertyRef_E_NOTFOUND
};

/* value */

#define SII_CCCONFIG_IADDR int  /** @todo [TBD] should move to ccconfig */
typedef SII_CCCONFIG_IADDR sii_addr_int;   /** @todo [TBD] should move to base_headers */

sii_enum (jsFValue_EType) {
    jsFValue_TYPE_VOID,
    jsFValue_TYPE_UNDEFINED,
    jsFValue_TYPE_NULL,
    jsFValue_TYPE_ERROR,
    jsFValue_TYPE_BOOLEAN_FALSE,
    jsFValue_TYPE_BOOLEAN_TRUE,
    jsFValue_TYPE_NUMBER_NAN,
    jsFValue_TYPE_NUMBER_NEGATIVE_ZERO,
    jsFValue_TYPE_NUMBER_POSITIVE_INFINITY,
    jsFValue_TYPE_NUMBER_NEGATIVE_INFINITY,
    jsFValue_TYPE_NUMBER_INTEGER,
    jsFValue_TYPE_NUMBER_DOUBLE,
    jsFValue_TYPE_STRING,
    jsFValue_TYPE_OBJECT,
    jsFValue_TYPE_OBJECTPROPENUM,
    jsFValue_TYPE_LAMBDA,
    jsFValue_TYPE_VARREF,
    jsFValue_TYPE_SUBSTRINGARRAY,
    jsFValue_TYPE_JSONPARSER,
    jsFValue_TYPE_JSONSTRINGIFIER,
    jsFValue_TYPE_GETTERSETTER,
#ifdef SII_CONFIG_LOOM
	jsFValue_TYPE_CONTEXT,
#endif
#ifdef SII_CONFIG_DEBUG
    jsFValue_TYPE_OPAQUE,  /* only used as a value of jsFValue::d.fType in the debug version */
#endif
    jsFValue_NTYPES
};

#ifdef SII_CONFIG_DEBUG
struct jsFValue_ {
    sii_addr_int fValue;
    struct {
        jsFValue_EType fType;
        union {
            struct {
                sii_double v;
            } n;
            struct {
                SII_ROM jsFCellString_vtbl *tbl;
                sii_int len;
                sii_wchar *buf;
            } s;
        } u;
    } d;
};
typedef struct jsFValue_ jsFValue;
#else
typedef sii_addr_int jsFValue;
#endif

SII_END_C_LINKAGE

#endif
