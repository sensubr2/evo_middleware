/*
	jsobjobj.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSOBJOBJ_H
#define SLIM_JSOBJOBJ_H

SLIM_BEGIN_C_LINKAGE

struct TJSCCodeInfo_ {
	slim_char *fFuncName;	/* function name */
	js_ccode fCCodeProc;
	slim_int fArgc;
	slim_jsccode_precheck_proc fPreCheckProc;
};

/* table structure for constructor register */

struct TJSCCodeTable_ {
	slim_char *fName;	/* property name */
	slim_int fLen;
	slim_int fAttr;
	TJSCCodeInfo fCCodeInfo;
};

typedef slim_bool (*js_proc_new_delay_obj)(TJSThread in_thrd, TJSObject in_proto_obj, TFixedString in_id, TJSDelayObjectBase *in_delay_obj, TJSValue *out_v);
struct TJSDelayObjectBase_ {
	js_proc_new_delay_obj fDelayNewProc;
};

struct TJSDelayObject_ {
	js_proc_new_delay_obj fDelayNewProc;
	js_proc_new_obj fObjNew;
};

struct TJSDelayPrototype_ {
	js_proc_new_delay_obj fDelayNewProc;	/* first member */
	js_proc_new_proto fProtoNew;
};

/* delay ccode object type */
struct TJSDelayCCodeObject_ {
	js_proc_new_delay_obj fDelayNewProc;	/* first member */
	slim_char *fName;	/* property name */
	slim_int fLen;
	slim_int fAttr;
	TJSCCodeInfo fCCodeInfo;
};

struct TJSDelayCConsObject_ {
	js_proc_new_delay_obj fDelayNewProc;	/* first member */
	slim_char *fName;	/* property name */
	slim_int fLen;
	slim_int fAttr;
	TJSCCodeInfo fCCodeInfo;
	js_proc_init_cons fConsInit;
	js_proc_new_proto fProtoNew;
};

#define TJSObjectObject_Get TJSObject_Get
#define TJSObjectObject_Put TJSObject_Put
#define TJSObjectObject_CanPut TJSObject_CanPut
#define TJSObjectObject_Delete TJSObject_Delete
#define TJSObjectObject_DefaultValue TJSObject_DefaultValue

/* API */



/* generic functions */



/* utility function */


/* delay object */


SLIM_END_C_LINKAGE

#endif
