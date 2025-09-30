/*
	jsglue.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JS_GLUE_H
#define SLIM_JS_GLUE_H

#include <jsb/jsbinding.h>

SLIM_BEGIN_C_LINKAGE

/*                    */
/* object identifiers */
/*                    */
typedef struct TJSClass_ TJSClass;
typedef struct iTJSContext_ iTJSContext, *TJSContext;
typedef struct iTJSThread_ iTJSThread, *TJSThread;
typedef struct iTJSObject_ iTJSObject, *TJSObject;
typedef jsFCell iTJSCell, *TJSCell;
typedef union TJSValue_ TJSValue;
typedef struct iTJSString_ iTJSString, *TJSString;
typedef struct iTJSFunction_ iTJSFunction, *TJSFunction;
typedef struct TJSStringFormatCookie_ TJSStringFormatCookie;

typedef struct TJSCCodeInfo_ TJSCCodeInfo;
typedef struct TJSCCodeObject_ TJSCCodeObject;
typedef struct TJSDelayCCodeObject_ TJSDelayCCodeObject;
typedef struct TJSDelayCCodeObjectContext_ TJSDelayCCodeObjectContext;
typedef struct TJSErrorObject_ TJSErrorObject;
typedef struct TJSFunctionObject_ TJSFunctionObject;
typedef struct TJSObjectObject_ TJSObjectObject;
typedef struct TJSCanPutInfo_ TJSCanPutInfo;
typedef struct TJSContextObject_ TJSContextObject;
typedef struct TJSEnumCookie_ TJSEnumCookie;
typedef struct TJSObjectClass_ TJSObjectClass;

typedef union TJSToken_ TJSToken; /* for debug */
typedef struct iTJSBind_ iTJSBind, *TJSBind; /* for debug */

/* Loom expansion */
typedef slim_opaque TJSScriptEngine;
typedef slim_opaque TJSBindContext;
typedef slim_opaque TJSGlobalObject;
typedef jsFState TJSRegArray;
typedef struct TJSGCRootList_ TJSGCRootList;

/*               */
/* function type */
/*               */
typedef slim_int (*js_apply_operator_proc)(TJSValue *self, slim_int in_attribute, slim_opaque in_userdata, TJSValue *out_value);
typedef void (*slim_jsccode_precheck_proc)(TJSThread in_thrd, TJSObject in_obj, TJSObject in_function, TJSRegArray *in_arg, slim_opaque in_precheck_data);
typedef void (*jsframe_userdata_delete_proc)(TJSThread in_thrd, slim_opaque *in_userdata);

typedef void (*js_ccode)(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_arg);

typedef slim_bool (*js_proc_new_delay_obj)(TJSThread in_thrd, TJSObject in_owner_obj, jsbFString *in_id, TJSDelayCCodeObject *in_delay_obj, jsFValue *out_v);

typedef slim_bool (*js_post_timeout_dialog_proc)(slim_opaque in_thread);
typedef void (*js_zap_timeout_related_commands_proc)(slim_opaque in_thread);

typedef slim_char * (*js_method_name)(TJSClass *in_class, TJSObject self);
typedef slim_char * (*js_method_typeof)(TJSClass *in_class, TJSObject self, slim_int *out_len);
typedef slim_bool (*js_method_get)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, jsFValue *out_v);
typedef slim_bool (*js_method_put)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, jsFValue *in_v, slim_int in_attr);
typedef slim_int (*js_method_can_put)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput);
typedef slim_bool (*js_method_has_property)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
typedef slim_bool (*js_method_delete)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop);
typedef slim_int (*js_method_default_value)(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
typedef slim_int (*js_method_first_enum_object)(TJSThread in_thrd, TJSObject in_obj, TJSObject *out_first_object);
typedef slim_int (*js_method_enum)(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id);
typedef void (*js_method_finalize)(TJSClass *in_class, TJSObject in_obj);
typedef slim_bool (*js_method_call)(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_reg);
typedef slim_int (*js_method_gc_count)(TJSClass *in_class, TJSObject in_obj);
typedef void (*js_method_gc_mark)(TJSClass *in_class, TJSObject in_obj, jsFGlobalState *in_gs);
typedef slim_int (*js_method_apply_operator)(TJSThread in_thrd, TJSObject self, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, jsFValue *out_value);
typedef slim_bool (*js_method_is_undetectable)(TJSClass *in_class, TJSObject self);
typedef slim_int (*js_method_define_getter_setter)(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object);

/*                                           */
/* pseudo structs (needs members in NF3core) */
/*                                           */
struct TJSCCodeInfo_ {
	sii_wchar *fFuncName;	/* function name */
	js_ccode fCCodeProc;
	slim_int fArgc;
	slim_jsccode_precheck_proc fPreCheckProc;
	SII_ROM jsbFNativeFunctionProc *fCallProcArray;
	SII_ROM jsbFNativeFunctionProc *fConstructProcArray;
};

struct TJSDelayCCodeObject_ {
	js_proc_new_delay_obj fDelayNewProc;	/* first member */
	sii_wchar *fName;	/* property name */
	slim_int fLen;
	slim_int fAttr;
	TJSCCodeInfo fCCodeInfo;
};

struct TJSDelayCCodeObjectContext_ {
	TJSObject fContextObject;
	TJSDelayCCodeObject *fDelayedFuncItem;
};

struct TJSObjectClass_ {
    slim_int fID;
	js_method_name		fNameProc;	/* toString() */
	js_method_gc_count	fGCCount;
	js_method_gc_mark	fGCMark;
	js_method_finalize	fFinalize;
	TJSClass            *fJSClass;
#if 0 /* [loom] be obsolete */
	js_method_typeof	fTypeofProc;	/* typeof */
	js_method_get		fGet;
	js_method_put		fPut;
	js_method_can_put	fCanPut;
	js_method_has_property	fHasProperty;
	js_method_delete	fDelete;
	js_method_default_value	fDefaultValue;
	js_method_first_enum_object fFirstEnumObject;
	js_method_enum		fEnumerate;
	js_method_call		fCall;
	js_method_apply_operator fApplyOperator;
	js_method_is_undetectable	fIsUndetectable;
	js_method_define_getter_setter fDefineGetterSetter;
#endif /* [loom] end be obsolete */
};

struct TJSCanPutInfo_ {
    slim_int fAttrFlag;
};

struct TJSEnumCookie_ {
	TJSObject fCurrentObj;
	slim_pix fCurrentPix;
    slim_int fEnumData;
};

/*             */
/* enum, const */
/*             */
enum {
	SLIM_OBJCLASS_JS_OBJECT = 0, /* for debug */
	SLIM_OBJCLASS_JS_FUNCTION, /* for debug */
    SLIM_OBJCLASS_JS_enums
};

enum {
	JS_CODETYPE_GLOBAL,
	JS_CODETYPE_EVAL,
	JS_CODETYPE_FUNCTIONDECLARATION
#ifndef STB_PATCHES_ST20
,
#endif /* STB_PATCHES_ST20 */
};

/* as the value of TJSThread_CType() */
enum {
	JS_C_RETURN
#ifndef STB_PATCHES_ST20
,
#endif /* STB_PATCHES_ST20 */
};

/* as the value for the 2nd arg of TJSThread_SetNative_Error() */
enum {
	JS_ERR_ERROR,
	JS_ERR_SYNTAXERROR,
	JS_ERR_TYPEERROR,
	JS_ERR_URIERROR,
	JS_ERRS
};

/* as the value for the 2nd arg of TJSContext_Prototype() */
enum {
	JS_CONTEXT_OBJECT_PROTOTYPE = 0
#ifndef STB_PATCHES_ST20
,
#endif /* STB_PATCHES_ST20 */
};

enum {
   	JS_FRAME_USERSTATE_INIT = 0
#ifndef STB_PATCHES_ST20
,
#endif /* STB_PATCHES_ST20 */
};

enum js_hint { /* for TDOMArgs_ToPrimitive() */
	JS_HINT_NOHINT,
	JS_HINT_STRING
#ifndef STB_PATCHES_ST20
,
#endif /* STB_PATCHES_ST20 */
};

enum {
	JS_PRM_USERDATA
};

/* definitions */
#define JS_A_NORMAL			0x00000000
#define JS_A_READONLY		0x00000001
#define JS_A_DONTENUM		0x00000002
#define JS_A_DONTDELETE		0x00000004
#define JS_A_GETTERSETTER	0x00000008 /* (== jsFProperty_FLAG_GETTERSETTER) for CanPut */
#define JS_A_TOSTRING		0x00000020 /* for CanPut */
#define JS_A_TONUMBER		0x00000040 /* for CanPut */
#define JS_A_HOST			0x00000200 /* for CanPut */

#define JSCLASS_FLAG_SUPPORT_ESMP             0x00000001
#define JSCLASS_FLAG_DISABLE_AUTO_SEMICOLON   0x00000002
#define JSCLASS_FLAG_REQUEST_GC               0x00000004
#define JSCLASS_FLAG_ESMP_STRICT_READONLY     0x00000008
#define JSCLASS_FLAG_CONTEXT_DELETED          0x00000040
#define JSCLASS_FLAG_GC_ON_DOC_PROG           0x00000080
#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
#define JSCLASS_FLAG_GC_RECOVER_MEMORY_CRISIS 0x00001000
#endif
#ifdef SLIM_CONFIG_DELAY_COLLECT_ALL_JSGC
#define JSCLASS_FLAG_REQUEST_COLLECT_ALL_GC   0x00002000
#endif
#define JSCLASS_FLAG_SCRIPT_EXECUTED_AFTERGC  0x00004000

#define JS_FUNCTION_FLAG_HIDE_SOURCE	0x00000020 /* for function.toString() */
#define JS_FUNCTION_FLAG_USE_LAST_VALUE	0x00000040 /* for eval */
#define JS_FUNCTION_FLAG_INHIBIT_RETURN	0x00000080 /* for global, eval */
#define JS_FUNCTION_FLAG_BINARY			0x00000100 /* input is binary */

#define JS_HASPROP_NONE			0x00000000 /* as 4th arg of TScriptEngine_DefaultHasProperty() */
#define JS_HASPROP_IGNOREHOST	0x00000001 /* ignore host property */

#define JS_OBJECTGET_FLAG_NONE	0x00000000

#define JS_OBJECT_GCSTART_CONSTANT (512) /* to control the number of calling JSGC */

#define js_obj_nil	slim_nil	/* obsoleted. use slim_nil */

#define JS_OBJ_GCLOCK		SLIM_JSGC_GEN_TEMPORARY
#define JS_OBJ_PERMANENT	SLIM_JSGC_GEN_PERMANENT /* for JSCCodeObject_New() */

#define SLIM_JSGC_GEN_PERMANENT (0xfe) /* for JSGC_CollectAll() */
#define SLIM_JSGC_GEN_TEMPORARY (0xfd) /* for JSGC_CollectYoung() */

#define JS_FRAME_USERDATA_NUM (4) /* from jsthread.h */

/* (from jsconfig.h) */
#ifndef JS_DEFAULT_GC_HEART_BEAT
#define JS_DEFAULT_GC_HEART_BEAT (5000) /* msec */
#endif

#ifndef JS_DEFAULT_GC_HEAD_ROOM
#define JS_DEFAULT_GC_HEAD_ROOM (3 * 1024 * 1024) /* bytes */
#endif

#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
#define JS_DEFAULT_MEMORY_CRISIS_GC_SWEEP_MAX_TIME (5000) /* msec, during recovering memory-crisis */
#endif

/* configuration (Loom expansion) */
#define JS_SSPARSE_MAXSTAY (300) /* msec, for JSThread_NewSS() */

/* Glue Definition */
#define JS_DBL(x) ((slim_double)(x))
#define JS_SetESMPMode(classe) ((classe)->fFlag |= (JSCLASS_FLAG_SUPPORT_ESMP|JSCLASS_FLAG_DISABLE_AUTO_SEMICOLON))
#define JS_SetESMPStrictReadOnlyMode(classe) ((classe)->fFlag |= JSCLASS_FLAG_ESMP_STRICT_READONLY)
#define TJSContext_First(classe) ((classe)->fContextFirst)
#define TJSContext_Next(classe, self) ((self)->fNext)
#define JSUserErrorObject_New(thrd, context_object, state) (JSErrorObject_New((thrd), (context_object), (state), JS_ERR_ERROR))
#define JSGC_CollectYoung(classe) (JSGC_Collect((classe), SLIM_JSGC_GEN_TEMPORARY))
#define JSGC_CollectAll(classe) (JSGC_Collect((classe), SLIM_JSGC_GEN_PERMANENT))
#define TJSString_Delete(self) (TJSString_Use(self, -1))
#define TJSThread_First(classe) ((classe)->fThreadFirst)
slim_int TJSThread_FrameUserState(TJSThread self);
#define TJSThread_SetFatalError(self) (TJSThread_SetMemoryError((self)))
#define TJSThread_SetSyntaxError(self) (TJSThread_SetNativeError(self, JS_ERR_SYNTAXERROR))
#define TJSThread_SetTypeError(self) (TJSThread_SetNativeError(self, JS_ERR_TYPEERROR))
#define TJSThread_SetURIError(self) (TJSThread_SetNativeError(self, JS_ERR_URIERROR))
void TJSThread_SetFrameUserState(TJSThread self, slim_int in_i);
#define TJSValue_Format(self, out_s) js_format_jsvalue(out_s, self)
#define TJSValue_SetUserData(vp, o) {(vp)->uUserData.fUserData = (o);}
#define TJSValue_UserData(vp) ((vp)->uUserData.fUserData)

/* debug */
#define SLIM_JS_DP(classe, args) ((void)0)
#define JSTHREAD_PUSH_USAGE(classe, usage) ((void)0)
#define JSTHREAD_POP_USAGE(classe) ((void)0)

/* detail */
#include <slim/jsglue/loom_jscontext.h>
#include <slim/jsglue/loom_jsstr.h>
#include <slim/jsglue/loom_jsval.h>
#include <slim/jsglue/loom_jsobj.h>
#include <slim/jsglue/loom_jsclass.h>
#include <slim/jsglue/loom_jsobjobj.h>
#include <slim/jsglue/loom_jsregary.h>
#include <slim/jsglue/loom_jsscope.h>
#include <slim/jsglue/loom_jsthread.h>
#include <slim/jsglue/loom_jsfunc.h>
#include <slim/jsglue/loom_jsutil.h>

SLIM_END_C_LINKAGE

#endif /* end !SLIM_JS_GLUE_H */
