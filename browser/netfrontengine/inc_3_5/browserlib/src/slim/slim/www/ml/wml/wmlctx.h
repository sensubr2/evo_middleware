/*
	wmlctx.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_CONTEXT_H
#define SLIM_WWW_WML_CONTEXT_H

#ifdef SLIM_CONFIG_USE_WML

SLIM_BEGIN_C_LINKAGE

/* VarTable */
typedef struct TWMLVariable_ TWMLVariable;
struct TWMLVariable_ {
	slim_opaque fNext;
	TString fName;
	TString fValue;
};

#define SLIM_WMLCTX_VARTABLE_SIZE 32
typedef struct TWMLVarTable_ TWMLVarTable;
struct TWMLVarTable_ {
	slim_int fRefCount;
	THash fHash;
	slim_opaque fTable[SLIM_WMLCTX_VARTABLE_SIZE];
};

/* Context */
#define SLIM_WMLCTX_FLAG_BACKBYERROR (0x00000001)
#define SLIM_WMLCTX_FLAG_RENOVATE	(0x00000002)

#define SLIM_WMLCTX_VARIABLECHARSET SLIM_CHARSET_UTF_8

typedef struct TWMLBrowserWindow_ TWMLBrowserWindow;

enum EWMLTransit_Action {
	SLIM_WMLTRANSIT_ACTION_UNKNOWN = 0,
	SLIM_WMLTRANSIT_ACTION_GO,
	SLIM_WMLTRANSIT_ACTION_PREV,
	SLIM_WMLTRANSIT_ACTION_REFRESH,
	SLIM_WMLTRANSIT_ACTION_NOOP,
	SLIM_WMLTRANSIT_ACTION_BACKBYERROR,
	SLIM_WMLTRANSIT_ACTION_FORW, /* history forward */
	SLIM_WMLTRANSIT_ACTION_RENOVATE,
	SLIM_WMLTRANSIT_ACTIONS
};

enum EWMLTransit_Trigger {
	SLIM_WMLTRANSIT_TRIGGER_UNKNOWN = 0,
	SLIM_WMLTRANSIT_TRIGGER_ANCHOR,
	SLIM_WMLTRANSIT_TRIGGER_FORWARD,
	SLIM_WMLTRANSIT_TRIGGER_BACKWARD,
	SLIM_WMLTRANSIT_TRIGGER_TIMER,
	SLIM_WMLTRANSIT_TRIGGER_PICK,
	SLIM_WMLTRANSIT_TRIGGER_DO,
#if 1 /* for SLIM_CONFIG_USE_WMLSCRIPT */
	SLIM_WMLTRANSIT_TRIGGER_SCRIPT,
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	SLIM_WMLTRANSIT_TRIGGERS
};

struct TWMLContext_ {
	TWMLContextClass *fClass;
	slim_int fFlag;
	slim_int fLoopCount;
	slim_int fLastTrigger;
	slim_int fLastAction;
	TWMLVarTable *fCurrentVarTable;
	TSpecList fVariableList;
	TWMLVarTable fPendingVarTable;
};

SLIM_END_C_LINKAGE

#endif /*SLIM_CONFIG_USE_WML*/

#endif







