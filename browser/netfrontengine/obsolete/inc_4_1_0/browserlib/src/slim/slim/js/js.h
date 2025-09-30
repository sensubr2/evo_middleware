/*
	js.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JS_H
#define SLIM_JS_H

#ifndef SLIM_CONFIG_LOOM

SLIM_BEGIN_C_LINKAGE

/*                    */
/* object identifiers */
/*                    */

typedef struct iTJSThread_ **TJSThread;
typedef struct iTJSFunction_ **TJSFunction;
typedef struct iTJSScope_ **TJSScope;
typedef struct iTJSContext_ **TJSContext;
typedef struct iTJSString_ **TJSString;
struct TJSStringFormatCookie_ {
	slim_char *fBuf;
	slim_int fBufLen;
	slim_int fIncrement;
	slim_int fOffset;
};
typedef struct TJSStringFormatCookie_ TJSStringFormatCookie;
typedef union TJSDebugInfo_ TJSDebugInfo;
typedef struct iTJSBindHash_ **TJSBindHash;
typedef struct iTJSDirectAccessor_ **TJSDirectAccessor;

/* js type */

typedef struct iTJSObject_ **TJSObject;
#define js_obj_nil	slim_nil	/* obsoleted. use slim_nil */
typedef slim_handle js_handle;
typedef slim_int	js_ctype;

typedef struct TJSClass_ TJSClass;
typedef struct TJSRegArray_ TJSRegArray;
typedef struct TJSIDList_ TJSIDList;
typedef struct TJSFunctionList_ TJSFunctionList;
typedef struct TJSCodeArray_ TJSCodeArray;
typedef struct TJSCodeLinearArray_ TJSCodeLinearArray;
struct TJSFunctionCodeVisit_ {
	slim_bool fLinear;
	slim_int fLength;
	void *fArray;
	union {
		TArrayVisit ArrayVisit;
		TLinearArrayVisit LinearArrayVisit;
	} u;
};
typedef struct TJSFunctionCodeVisit_ TJSFunctionCodeVisit;
typedef struct TJSObjectClass_ TJSObjectClass;
typedef struct TJSCCodeTable_ TJSCCodeTable;
typedef struct TJSDelayObjectBase_ TJSDelayObjectBase;
typedef struct TJSDelayObject_ TJSDelayObject; 
typedef struct TJSDelayPrototype_ TJSDelayPrototype;
typedef struct TJSDelayCCodeObject_ TJSDelayCCodeObject;
typedef struct TJSDelayCConsObject_ TJSDelayCConsObject;
typedef struct TJSCCodeInfo_ TJSCCodeInfo;

struct TJSAddr_ {
	slim_int dummy;
};
typedef struct TJSAddr_ *TJSAddr;

/* function type */
typedef void (*js_ccode)(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_arg);
typedef void (*slim_jsccode_precheck_proc)(TJSThread in_thrd, TJSObject in_obj, TJSObject in_function, TJSRegArray *in_arg, slim_opaque in_precheck_data);
typedef slim_bool (*js_proc_init_cons)(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
typedef TJSObject (*js_proc_new_obj)(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
typedef TJSObject (*js_proc_new_proto)(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
typedef TJSString (*jsdate_make_date_string_proc)(slim_bool in_valid, slim_time *in_time, slim_int in_type, slim_int in_charset);

SLIM_END_C_LINKAGE

/* include files */

#include <slim/js/jsval.h>
#include <slim/js/jsspl.h>
#include <slim/js/jslist.h>
#include <slim/js/jsthread.h>
#include <slim/js/jscntxt.h>
#include <slim/js/jsgc.h>
#include <slim/js/jsdebug.h>
#include <slim/js/jsobj.h>
#include <slim/js/jsclass.h>

/* Object Class */

#include <slim/js/jsobjobj.h>
#include <slim/js/jsfunc.h>
#include <slim/js/jsarray.h>
#include <slim/js/jsdate.h>
#include <slim/js/jsregexp.h>
#include <slim/js/jserr.h>

#endif /* end !SLIM_CONFIG_LOOM */
#endif
