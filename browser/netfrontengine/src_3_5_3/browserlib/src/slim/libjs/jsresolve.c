/*
	jsresolve.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>
#endif

/* context */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSContextObjectClass =
{
	SLIM_OBJCLASS_JS_CONTEXT,
	TJSContextObject_NameProc,	/* fNameProc */
	TJSContextObject_TypeofProc,	/* fTypeofProc */
	TJSContextObject_Get,	/* fGet */
	TJSContextObject_Put,	/* fPut */
	TJSContextObject_CanPut,	/* fCanPut */
	TJSContextObject_HasProperty,	/* fHasProperty */
	TJSContextObject_Delete,	/* fDelete */
	TJSContextObject_DefaultValue,	/* fDefaultValue */
	slim_nil,	/* fFirstEnumObject */
	TJSContextObject_Enumerate,	/* fEnumerate */
	TJSContextObject_Finalize,	/* fFinalize */
	slim_nil,	/* fConstruct */
	slim_nil,	/* fCall */
	slim_nil,	/* fHasInstance */
	slim_nil,	/* fGCCount */
	TJSContextObject_GCMark,	/* fGCMark */
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	slim_nil,	/* fDefineGetterSetter */
	slim_nil
};

/* array */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSArrayObjectClass =
{
	SLIM_OBJCLASS_JS_ARRAY,
	TJSArrayObject_NameProc,
	TJSObject_TypeofProc,
	TJSObject_Get,
	TJSArrayObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSArrayPrototype_BindDelayCCodeObj[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toString, TJSArrayPrototype_toString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toLocaleString, SLIM_TKLEN_JSTOKEN_toLocaleString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toLocaleString, TJSArrayPrototype_toLocaleString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_concat, SLIM_TKLEN_JSTOKEN_concat, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_concat, TJSArrayPrototype_concat, 1, slim_nil}},
	/* Mozilla, concat.length is 0 */
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_join, SLIM_TKLEN_JSTOKEN_join, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_join, TJSArrayPrototype_join, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_pop, SLIM_TKLEN_JSTOKEN_pop, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_pop, TJSArrayPrototype_pop, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_push, SLIM_TKLEN_JSTOKEN_push, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_push, TJSArrayPrototype_push, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_reverse, SLIM_TKLEN_JSTOKEN_reverse, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_reverse, TJSArrayPrototype_reverse, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_shift, SLIM_TKLEN_JSTOKEN_shift, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_shift, TJSArrayPrototype_shift, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_slice, SLIM_TKLEN_JSTOKEN_slice, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_slice, TJSArrayPrototype_slice, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_sort, SLIM_TKLEN_JSTOKEN_sort, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_sort, TJSArrayPrototype_sort, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_splice, SLIM_TKLEN_JSTOKEN_splice, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_splice, TJSArrayPrototype_splice, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_unshift, SLIM_TKLEN_JSTOKEN_unshift, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_unshift, TJSArrayPrototype_unshift, 1, slim_nil}},
#ifdef SLIM_CONFIG_USE_HBBTV
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_indexOf, SLIM_TKLEN_JSTOKEN_indexOf, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_indexOf, TJSArrayPrototype_indexOf, 2, slim_nil}},
#endif /* SLIM_CONFIG_USE_HBBTV */
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_Array =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_Array, SLIM_TKLEN_JSTOKEN_Array, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_Array, TJSGlobalObject_Array, 1, slim_nil},
	slim_nil,
	JSArrayPrototype_New
};

/* boolean */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSBooleanObjectClass =
{
	SLIM_OBJCLASS_JS_BOOLEAN,
	TJSBooleanObject_NameProc,
	TJSObject_TypeofProc,
	TJSObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSBooleanPrototype_MethodTable[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toString, TJSBooleanPrototype_toString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_valueOf, SLIM_TKLEN_JSTOKEN_valueOf, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_valueOf, TJSBooleanPrototype_valueOf, 0, slim_nil}},
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_Boolean =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_Boolean, SLIM_TKLEN_JSTOKEN_Boolean, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_Boolean, JSBooleanObject_Boolean, 1, slim_nil},
	slim_nil,
	JSBooleanPrototype_New
};


/* date */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSDateObjectClass =
{
	SLIM_OBJCLASS_JS_DATE,
	TJSDateObject_NameProc,
	TJSObject_TypeofProc,
	TJSObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSDateObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSDate_BindDelayCCodeObj[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_parse, SLIM_TKLEN_JSTOKEN_parse, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_parse, TJSDate_parse, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_UTC, SLIM_TKLEN_JSTOKEN_UTC, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_UTC, TJSDate_UTC, 7, slim_nil}},
};

#define TJSDatePrototype_toGMTString TJSDatePrototype_toUTCString

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSDatePrototype_BindDelayCCodeObj[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toString, TJSDatePrototype_toString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toDateString, SLIM_TKLEN_JSTOKEN_toDateString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toDateString, TJSDatePrototype_toDateString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toTimeString, SLIM_TKLEN_JSTOKEN_toTimeString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toTimeString, TJSDatePrototype_toTimeString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toLocaleString, SLIM_TKLEN_JSTOKEN_toLocaleString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toLocaleString, TJSDatePrototype_toLocaleString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toLocaleDateString, SLIM_TKLEN_JSTOKEN_toLocaleDateString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toLocaleDateString, TJSDatePrototype_toLocaleDateString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toLocaleTimeString, SLIM_TKLEN_JSTOKEN_toLocaleTimeString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toLocaleTimeString, TJSDatePrototype_toLocaleTimeString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toUTCString, SLIM_TKLEN_JSTOKEN_toUTCString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toUTCString, TJSDatePrototype_toUTCString, 0, slim_nil}},
	/* Ugh!: toUTCString and toGMTString indicate a same function object. */
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toGMTString, SLIM_TKLEN_JSTOKEN_toGMTString, JS_A_DONTENUM|JS_A_DATE_ANNEX,
		{SLIM_TKNAM_JSTOKEN_toGMTString, TJSDatePrototype_toGMTString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_valueOf, SLIM_TKLEN_JSTOKEN_valueOf, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_valueOf, TJSDatePrototype_valueOf, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getTime, SLIM_TKLEN_JSTOKEN_getTime, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_getTime, TJSDatePrototype_getTime, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getYear, SLIM_TKLEN_JSTOKEN_getYear, JS_A_DONTENUM|JS_A_DATE_ANNEX,
		{SLIM_TKNAM_JSTOKEN_getYear, TJSDatePrototype_getYear, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getFullYear, SLIM_TKLEN_JSTOKEN_getFullYear, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getFullYear, TJSDatePrototype_getFullYear, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getUTCFullYear, SLIM_TKLEN_JSTOKEN_getUTCFullYear, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getUTCFullYear, TJSDatePrototype_getUTCFullYear, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getMonth, SLIM_TKLEN_JSTOKEN_getMonth, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getMonth, TJSDatePrototype_getMonth, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getUTCMonth, SLIM_TKLEN_JSTOKEN_getUTCMonth, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getUTCMonth, TJSDatePrototype_getUTCMonth, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getDate, SLIM_TKLEN_JSTOKEN_getDate, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getDate, TJSDatePrototype_getDate, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getUTCDate, SLIM_TKLEN_JSTOKEN_getUTCDate, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getUTCDate, TJSDatePrototype_getUTCDate, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getDay, SLIM_TKLEN_JSTOKEN_getDay, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getDay, TJSDatePrototype_getDay, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getUTCDay, SLIM_TKLEN_JSTOKEN_getUTCDay, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getUTCDay, TJSDatePrototype_getUTCDay, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getHours, SLIM_TKLEN_JSTOKEN_getHours, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getHours, TJSDatePrototype_getHours, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getUTCHours, SLIM_TKLEN_JSTOKEN_getUTCHours, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getUTCHours, TJSDatePrototype_getUTCHours, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getMinutes, SLIM_TKLEN_JSTOKEN_getMinutes, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getMinutes, TJSDatePrototype_getMinutes, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getUTCMinutes, SLIM_TKLEN_JSTOKEN_getUTCMinutes, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getUTCMinutes, TJSDatePrototype_getUTCMinutes, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getSeconds, SLIM_TKLEN_JSTOKEN_getSeconds, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getSeconds, TJSDatePrototype_getSeconds, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getUTCSeconds, SLIM_TKLEN_JSTOKEN_getUTCSeconds, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getUTCSeconds, TJSDatePrototype_getUTCSeconds, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getMilliseconds, SLIM_TKLEN_JSTOKEN_getMilliseconds, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getMilliseconds, TJSDatePrototype_getMilliseconds, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getUTCMilliseconds, SLIM_TKLEN_JSTOKEN_getUTCMilliseconds, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getUTCMilliseconds, TJSDatePrototype_getUTCMilliseconds, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_getTimezoneOffset, SLIM_TKLEN_JSTOKEN_getTimezoneOffset, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_getTimezoneOffset, TJSDatePrototype_getTimezoneOffset, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setTime, SLIM_TKLEN_JSTOKEN_setTime, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_setTime, TJSDatePrototype_setTime, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setYear, SLIM_TKLEN_JSTOKEN_setYear, JS_A_DONTENUM|JS_A_DATE_ANNEX,
		{SLIM_TKNAM_JSTOKEN_setYear, TJSDatePrototype_setYear, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setFullYear, SLIM_TKLEN_JSTOKEN_setFullYear, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setFullYear, TJSDatePrototype_setFullYear, 3, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setUTCFullYear, SLIM_TKLEN_JSTOKEN_setUTCFullYear, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setUTCFullYear, TJSDatePrototype_setUTCFullYear, 3, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setMonth, SLIM_TKLEN_JSTOKEN_setMonth, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setMonth, TJSDatePrototype_setMonth, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setUTCMonth, SLIM_TKLEN_JSTOKEN_setUTCMonth, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setUTCMonth, TJSDatePrototype_setUTCMonth, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setDate, SLIM_TKLEN_JSTOKEN_setDate, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setDate, TJSDatePrototype_setDate, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setUTCDate, SLIM_TKLEN_JSTOKEN_setUTCDate, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setUTCDate, TJSDatePrototype_setUTCDate, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setHours, SLIM_TKLEN_JSTOKEN_setHours, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setHours, TJSDatePrototype_setHours, 4, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setUTCHours, SLIM_TKLEN_JSTOKEN_setUTCHours, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setUTCHours, TJSDatePrototype_setUTCHours, 4, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setMinutes, SLIM_TKLEN_JSTOKEN_setMinutes, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setMinutes, TJSDatePrototype_setMinutes, 3, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setUTCMinutes, SLIM_TKLEN_JSTOKEN_setUTCMinutes, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setUTCMinutes, TJSDatePrototype_setUTCMinutes, 3, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setSeconds, SLIM_TKLEN_JSTOKEN_setSeconds, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setSeconds, TJSDatePrototype_setSeconds, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setUTCSeconds, SLIM_TKLEN_JSTOKEN_setUTCSeconds, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setUTCSeconds, TJSDatePrototype_setUTCSeconds, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setMilliseconds, SLIM_TKLEN_JSTOKEN_setMilliseconds, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setMilliseconds, TJSDatePrototype_setMilliseconds, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_setUTCMilliseconds, SLIM_TKLEN_JSTOKEN_setUTCMilliseconds, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_setUTCMilliseconds, TJSDatePrototype_setUTCMilliseconds, 1, slim_nil}},
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_Date =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_Date, SLIM_TKLEN_JSTOKEN_Date, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_Date, TJSGlobalObject_Date, 7, slim_nil},
	TJSDate_Initialize, 
	JSDatePrototype_New
};


/* error */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSErrorObjectClass =
{
	SLIM_OBJCLASS_JS_ERROR,
	TJSErrorObject_NameProc,
	TJSObject_TypeofProc,
	TJSObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSErrorPrototype_BindDelayCCodeObj[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toString, TJSErrorPrototype_toString, 1, slim_nil}},
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_Error =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_Error, SLIM_TKLEN_JSTOKEN_Error, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_Error, TJSGlobalObject_Error, 1, slim_nil},
	slim_nil,
	JSErrorPrototype_New
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_EvalError =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_EvalError, SLIM_TKLEN_JSTOKEN_EvalError, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_EvalError, TJSGlobalObject_EvalError, 1, slim_nil},
	slim_nil,
	JSEvalErrorPrototype_New
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_RangeError =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_RangeError, SLIM_TKLEN_JSTOKEN_RangeError, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_RangeError, TJSGlobalObject_RangeError, 1, slim_nil},
	slim_nil,
	JSRangeErrorPrototype_New
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_ReferenceError =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_ReferenceError, SLIM_TKLEN_JSTOKEN_ReferenceError, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_ReferenceError, TJSGlobalObject_ReferenceError, 1, slim_nil},
	slim_nil,
	JSReferenceErrorPrototype_New
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_SyntaxError =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_SyntaxError, SLIM_TKLEN_JSTOKEN_SyntaxError, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_SyntaxError, TJSGlobalObject_SyntaxError, 1, slim_nil},
	slim_nil,
	JSSyntaxErrorPrototype_New
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_TypeError =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_TypeError, SLIM_TKLEN_JSTOKEN_TypeError, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_TypeError, TJSGlobalObject_TypeError, 1, slim_nil},
	slim_nil,
	JSTypeErrorPrototype_New
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_URIError =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_URIError, SLIM_TKLEN_JSTOKEN_URIError, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_URIError, TJSGlobalObject_URIError, 1, slim_nil},
	slim_nil,
	JSURIErrorPrototype_New
};


/* function */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSArgumentsObjectClass =
{
	SLIM_OBJCLASS_JS_ARGUMENTS,
	TJSArgumentsObject_NameProc,
	TJSObject_TypeofProc,
	TJSArgumentsObject_Get,
	TJSArgumentsObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	TJSArgumentsObject_GCMark,	/* fGCMark */
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	slim_nil,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSDelayObject cSlim_JSDelayObject_Arguments =
	{JSDelayArgumentsObject_New, slim_nil};

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSLocalObjectClass =
{
	SLIM_OBJCLASS_JS_LOCAL,
	TJSLocalObject_NameProc,
	TJSObject_TypeofProc,
	TJSObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	TJSObject_ApplyOperator,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSLocalHashObjectClass =
{
	SLIM_OBJCLASS_JS_LOCAL,
	TJSLocalObject_NameProc,
	TJSObject_TypeofProc,
	TJSHashObject_Get,
	TJSHashObject_Put,
	TJSHashObject_CanPut,
	TJSHashObject_HasProperty,
	TJSHashObject_Delete,
	TJSHashObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSHashObject_Enumerate,
	TJSHashObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	TJSHashObject_GCMark,
	TJSHashObject_ApplyOperator,	/* fApplyOperator */
	TJSHashObject_PeekDirectAccessor,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSFunctionObjectClass =
{
	SLIM_OBJCLASS_JS_FUNCTION,
	TJSFunctionObject_NameProc,
	TJSFunctionObject_TypeofProc,
	TJSFunctionObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSFunctionObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSFunctionObject_Finalize,
	TJSFunctionObject_Construct,
	TJSFunctionObject_Call,
	TJSFunctionObject_HasInstance,
	slim_nil,
	TJSFunctionObject_GCMark,	/* fGCMark */
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSCCodeObjectClass =
{
	SLIM_OBJCLASS_JS_CCODE,
	TJSCCodeObject_NameProc,
	TJSFunctionObject_TypeofProc,
	TJSCCodeObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSCCodeObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSCCodeObject_Finalize,
	TJSCCodeObject_Construct,
	TJSCCodeObject_Call,
	TJSFunctionObject_HasInstance,
	slim_nil,
	TJSCCodeObject_GCMark,	/* fGCMark */
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSCCodeTable cSlim_JSFunctionClass_InitializeTable =
{
	SLIM_TKNAM_JSTOKEN_Function, SLIM_TKLEN_JSTOKEN_Function, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_Function, TJSGlobalObject_Function, 1, slim_nil},
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSFunctionPrototype_DelayCCodeObjTable[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toString, TJSFunctionPrototype_toString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_apply, SLIM_TKLEN_JSTOKEN_apply, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_apply, TJSFunctionPrototype_apply, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_call, SLIM_TKLEN_JSTOKEN_call, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_call, TJSFunctionPrototype_call, 2, slim_nil}},
};

SLIM_PRIVATE SLIM_ROM TJSCCodeInfo cSlim_JSFunctionPrototype = 
{
	SLIM_T("prototype"), TJSFunctionPrototype_Prototype, 0, slim_nil
};

/* global */

#ifdef JS_CONFIG_CONSOLE_DOCUMENT_WRITE
#define TJSGlobalObject_alert TJSGlobalObject_JS_DP
#define TJSGlobalObject_write TJSGlobalObject_JS_DP
#endif

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSGlobalObject_BindFunction[] =
{
#ifdef JS_CONFIG_CONSOLE_DOCUMENT_WRITE
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_alert, SLIM_TKLEN_JSTOKEN_alert, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_alert, TJSGlobalObject_alert, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_write, SLIM_TKLEN_JSTOKEN_write, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_write, TJSGlobalObject_write, 1, slim_nil}},
#endif
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_eval, SLIM_TKLEN_JSTOKEN_eval, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_eval, TJSGlobalObject_eval, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_parseInt, SLIM_TKLEN_JSTOKEN_parseInt, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_parseInt, TJSGlobalObject_parseInt, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_parseFloat, SLIM_TKLEN_JSTOKEN_parseFloat, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_parseFloat, TJSGlobalObject_parseFloat, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_isNaN, SLIM_TKLEN_JSTOKEN_isNaN, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_isNaN, TJSGlobalObject_isNaN, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_isFinite, SLIM_TKLEN_JSTOKEN_isFinite, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_isFinite, TJSGlobalObject_isFinite, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_escape, SLIM_TKLEN_JSTOKEN_escape, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_escape, TJSGlobalObject_escape, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_unescape, SLIM_TKLEN_JSTOKEN_unescape, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_unescape, TJSGlobalObject_unescape, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_encodeURI, SLIM_TKLEN_JSTOKEN_encodeURI, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_encodeURI, TJSGlobalObject_encodeURI, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_encodeURIComponent, SLIM_TKLEN_JSTOKEN_encodeURIComponent, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_encodeURIComponent, TJSGlobalObject_encodeURIComponent, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_decodeURI, SLIM_TKLEN_JSTOKEN_decodeURI, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_decodeURI, TJSGlobalObject_decodeURI, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_decodeURIComponent, SLIM_TKLEN_JSTOKEN_decodeURIComponent, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_decodeURIComponent, TJSGlobalObject_decodeURIComponent, 1, slim_nil}},
};


/* math */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSMathObjectClass =
{
	SLIM_OBJCLASS_JS_MATH,
	TJSMathObject_NameProc,
	TJSObject_TypeofProc,
	TJSObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSMathObject_BindFunction[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_abs, SLIM_TKLEN_JSTOKEN_abs, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_abs, TJSMathObject_abs, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_ceil, SLIM_TKLEN_JSTOKEN_ceil, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_ceil, TJSMathObject_ceil, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_floor, SLIM_TKLEN_JSTOKEN_floor, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_floor, TJSMathObject_floor, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_max, SLIM_TKLEN_JSTOKEN_max, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_max, TJSMathObject_max, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_min, SLIM_TKLEN_JSTOKEN_min, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_min, TJSMathObject_min, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_random, SLIM_TKLEN_JSTOKEN_random, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_random, TJSMathObject_random, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_round, SLIM_TKLEN_JSTOKEN_round, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_round, TJSMathObject_round, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_acos, SLIM_TKLEN_JSTOKEN_acos, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_acos, TJSMathObject_acos, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_asin, SLIM_TKLEN_JSTOKEN_asin, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_asin, TJSMathObject_asin, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_atan, SLIM_TKLEN_JSTOKEN_atan, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_atan, TJSMathObject_atan, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_atan2, SLIM_TKLEN_JSTOKEN_atan2, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_atan2, TJSMathObject_atan2, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_cos, SLIM_TKLEN_JSTOKEN_cos, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_cos, TJSMathObject_cos, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_exp, SLIM_TKLEN_JSTOKEN_exp, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_exp, TJSMathObject_exp, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_log, SLIM_TKLEN_JSTOKEN_log, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_log, TJSMathObject_log, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_pow, SLIM_TKLEN_JSTOKEN_pow, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_pow, TJSMathObject_pow, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_sin, SLIM_TKLEN_JSTOKEN_sin, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_sin, TJSMathObject_sin, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_sqrt, SLIM_TKLEN_JSTOKEN_sqrt, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_sqrt, TJSMathObject_sqrt, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_tan, SLIM_TKLEN_JSTOKEN_tan, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_tan, TJSMathObject_tan, 1, slim_nil}},
};

SLIM_PRIVATE SLIM_ROM TJSDelayObject cSlim_JSDelayObject_Math =
	{JSDelayObject_New, JSMathObject_New};


/* number */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSNumberObjectClass =
{
	SLIM_OBJCLASS_JS_NUMBER,
	TJSNumberObject_NameProc,
	TJSObject_TypeofProc,
	TJSObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSNumberPrototype_BindMethod[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toString, TJSNumberPrototype_toString, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toLocaleString, SLIM_TKLEN_JSTOKEN_toLocaleString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toLocaleString, TJSNumberPrototype_toLocaleString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_valueOf, SLIM_TKLEN_JSTOKEN_valueOf, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_valueOf, TJSNumberPrototype_valueOf, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toFixed, SLIM_TKLEN_JSTOKEN_toFixed, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_toFixed, TJSNumberPrototype_toFixed, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toExponential, SLIM_TKLEN_JSTOKEN_toExponential, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_toExponential, TJSNumberPrototype_toExponential, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toPrecision, SLIM_TKLEN_JSTOKEN_toPrecision, JS_A_DONTENUM|JS_A_USE_DOUBLE,
		{SLIM_TKNAM_JSTOKEN_toPrecision, TJSNumberPrototype_toPrecision, 1, slim_nil}},
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_Number =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_Number, SLIM_TKLEN_JSTOKEN_Number, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_Number, TJSGlobalObject_Number, 1, slim_nil},
	TJSNumberConstructor_Initialize, 
	JSNumberPrototype_New
};


/* object object */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSObjectObjectClass =
{
	SLIM_OBJCLASS_JS_OBJECT,
	TJSObjectObject_NameProc,
	TJSObject_TypeofProc,
	TJSObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	TJSObject_ApplyOperator,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSCCodeTable cSlim_JSObjectClass_InitializeTable =
{
	SLIM_TKNAM_JSTOKEN_Object, SLIM_TKLEN_JSTOKEN_Object, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_Object, TJSGlobalObject_Object, 1, slim_nil},
};

SLIM_PRIVATE SLIM_ROM TJSDelayPrototype cSlim_JSDelayPrototype_New = { JSDelayPrototype_New, JSFunctionInstancePrototype_New };

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSObjectPrototype_BindMethod[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toString, TJSObjectPrototype_toString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toLocaleString, SLIM_TKLEN_JSTOKEN_toLocaleString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toLocaleString, TJSObjectPrototype_toLocaleString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_valueOf, SLIM_TKLEN_JSTOKEN_valueOf, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_valueOf, TJSObjectPrototype_valueOf, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_hasOwnProperty, SLIM_TKLEN_JSTOKEN_hasOwnProperty, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_hasOwnProperty, TJSObjectPrototype_hasOwnProperty, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_isPrototypeOf, SLIM_TKLEN_JSTOKEN_isPrototypeOf, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_isPrototypeOf, TJSObjectPrototype_isPrototypeOf, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_propertyIsEnumerable, SLIM_TKLEN_JSTOKEN_propertyIsEnumerable, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_propertyIsEnumerable, TJSObjectPrototype_propertyIsEnumerable, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN___defineGetter__, SLIM_TKLEN_JSTOKEN___defineGetter__, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN___defineGetter__, TJSObjectPrototype___defineGetter__, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN___defineSetter__, SLIM_TKLEN_JSTOKEN___defineSetter__, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN___defineSetter__, TJSObjectPrototype___defineSetter__, 1, slim_nil}},
};

/* RegExp */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSRegExpObjectClass =
{
	SLIM_OBJCLASS_JS_REGEXP,
	TJSRegExpObject_NameProc,
	TJSObject_TypeofProc,
	TJSObject_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSRegExpObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSRegExpPrototype_BindMethod[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toString, TJSRegExpPrototype_toString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_compile, SLIM_TKLEN_JSTOKEN_compile, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_compile, TJSRegExpPrototype_compile, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_exec, SLIM_TKLEN_JSTOKEN_exec, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_exec, TJSRegExpPrototype_exec, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_test, SLIM_TKLEN_JSTOKEN_test, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_test, TJSRegExpPrototype_test, 1, slim_nil}},
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_RegExp =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_RegExp, SLIM_TKLEN_JSTOKEN_RegExp, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_RegExp, JSRegExpObject_RegExp, 2, slim_nil},
	slim_nil,
	JSRegExpPrototype_New
};


/* string */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSStringObjectClass =
{
	SLIM_OBJCLASS_JS_STRING,
	TJSStringObject_NameProc,
	TJSObject_TypeofProc,
	TJSStringObject_Get,
	TJSStringObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSStringObject_Delete,
	TJSStringObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSStringObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSStringConstructor_BindFunction[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_fromCharCode, SLIM_TKLEN_JSTOKEN_fromCharCode, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_fromCharCode, TJSStringConstructor_fromCharCode, 1, slim_nil}},
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSStringPrototype_BindMethod[] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toString, TJSStringPrototype_toString, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_valueOf, SLIM_TKLEN_JSTOKEN_valueOf, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_valueOf, TJSStringPrototype_valueOf, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_charAt, SLIM_TKLEN_JSTOKEN_charAt, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_charAt, TJSStringPrototype_charAt, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_charCodeAt, SLIM_TKLEN_JSTOKEN_charCodeAt, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_charCodeAt, TJSStringPrototype_charCodeAt, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_concat, SLIM_TKLEN_JSTOKEN_concat, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_concat, TJSStringPrototype_concat, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_indexOf, SLIM_TKLEN_JSTOKEN_indexOf, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_indexOf, TJSStringPrototype_indexOf, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_lastIndexOf, SLIM_TKLEN_JSTOKEN_lastIndexOf, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_lastIndexOf, TJSStringPrototype_lastIndexOf, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_localeCompare, SLIM_TKLEN_JSTOKEN_localeCompare, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_localeCompare, TJSStringPrototype_localeCompare, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_slice, SLIM_TKLEN_JSTOKEN_slice, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_slice, TJSStringPrototype_slice, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_substring, SLIM_TKLEN_JSTOKEN_substring, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_substring, TJSStringPrototype_substring, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_substr, SLIM_TKLEN_JSTOKEN_substr, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_substr, TJSStringPrototype_substr, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_split, SLIM_TKLEN_JSTOKEN_split, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_split, TJSStringPrototype_split, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_match, SLIM_TKLEN_JSTOKEN_match, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_match, TJSStringPrototype_match, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_replace, SLIM_TKLEN_JSTOKEN_replace, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_replace, TJSStringPrototype_replace, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_search, SLIM_TKLEN_JSTOKEN_search, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_search, TJSStringPrototype_search, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toLowerCase, SLIM_TKLEN_JSTOKEN_toLowerCase, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toLowerCase, TJSStringPrototype_toLowerCase, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toLocaleLowerCase, SLIM_TKLEN_JSTOKEN_toLocaleLowerCase, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toLocaleLowerCase, TJSStringPrototype_toLocaleLowerCase, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toUpperCase, SLIM_TKLEN_JSTOKEN_toUpperCase, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toUpperCase, TJSStringPrototype_toUpperCase, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_toLocaleUpperCase, SLIM_TKLEN_JSTOKEN_toLocaleUpperCase, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_toLocaleUpperCase, TJSStringPrototype_toLocaleUpperCase, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_anchor, SLIM_TKLEN_JSTOKEN_anchor, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_anchor, TJSStringPrototype_anchor, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_link, SLIM_TKLEN_JSTOKEN_link, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_link, TJSStringPrototype_link, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_fontcolor, SLIM_TKLEN_JSTOKEN_fontcolor, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_fontcolor, TJSStringPrototype_fontcolor, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_fontsize, SLIM_TKLEN_JSTOKEN_fontsize, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_fontsize, TJSStringPrototype_fontsize, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_big, SLIM_TKLEN_JSTOKEN_big, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_big, TJSStringPrototype_big, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_blink, SLIM_TKLEN_JSTOKEN_blink, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_blink, TJSStringPrototype_blink, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_bold, SLIM_TKLEN_JSTOKEN_bold, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_bold, TJSStringPrototype_bold, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_fixed, SLIM_TKLEN_JSTOKEN_fixed, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_fixed, TJSStringPrototype_fixed, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_italics, SLIM_TKLEN_JSTOKEN_italics, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_italics, TJSStringPrototype_italics, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_small, SLIM_TKLEN_JSTOKEN_small, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_small, TJSStringPrototype_small, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_strike, SLIM_TKLEN_JSTOKEN_strike, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_strike, TJSStringPrototype_strike, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_sub, SLIM_TKLEN_JSTOKEN_sub, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_sub, TJSStringPrototype_sub, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_TKNAM_JSTOKEN_sup, SLIM_TKLEN_JSTOKEN_sup, JS_A_DONTENUM,
		{SLIM_TKNAM_JSTOKEN_sup, TJSStringPrototype_sup, 0, slim_nil}},
};

SLIM_PRIVATE SLIM_ROM TJSDelayCConsObject cSlim_JSDelayCConsObject_String =
{
	JSDelayCConsObject_New, SLIM_TKNAM_JSTOKEN_String, SLIM_TKLEN_JSTOKEN_String, JS_A_DONTENUM,
	{SLIM_TKNAM_JSTOKEN_String, TJSGlobalObject_String, 1, slim_nil},
	TJSStringConstructor_Initialize, 
	JSStringPrototype_New
};

/* dormant object */

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSDormantObjectClass =
{
	SLIM_OBJCLASS_JS_DORMANT,
	TJSDormantObject_NameProc,
	TJSDormantObject_TypeofProc,
	TJSDormantObject_Get,
	TJSDormantObject_Put,
	TJSDormantObject_CanPut,
	TJSDormantObject_HasProperty,
	TJSDormantObject_Delete,
	TJSDormantObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSDormantObject_Enumerate,
	TJSDormantObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil,	/* fApplyOperator */
	slim_nil,	/* fPeekDirectAccessor */
	slim_nil,	/* fIsUndetectable */
	TJSObjectObject_DefineGetterSetter,	/* fDefineGetterSetter */
	slim_nil
};

/* progressive parse */

SLIM_PRIVATE SLIM_ROM TJSCCodeInfo cSlim_JSParseScript = 
{
	SLIM_T("ParseScript"), TJSThread_ParseScript, 0, slim_nil
};

/* */

void
JS_SetClassTables(TJSClass *in_class)
{
	in_class->fJSContextObjectClass = (TJSObjectClass *)&cSlim_JSContextObjectClass;

	in_class->fJSArrayObjectClass = (TJSObjectClass *)&cSlim_JSArrayObjectClass;
	in_class->fJSArrayPrototype_BindDelayCCodeObj = (TJSDelayCCodeObject *)&cSlim_JSArrayPrototype_BindDelayCCodeObj;
	in_class->fJSArrayPrototype_Size_BindDelayCCodeObj = SLIM_ARRAYSIZE(cSlim_JSArrayPrototype_BindDelayCCodeObj);
	in_class->fJSDelayCConsObject_Array = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_Array;

	in_class->fJSBooleanObjectClass = (TJSObjectClass *)&cSlim_JSBooleanObjectClass;
	in_class->fJSBooleanPrototype_MethodTable = (TJSDelayCCodeObject *)&cSlim_JSBooleanPrototype_MethodTable;
	in_class->fJSBooleanPrototype_Size_MethodTable = SLIM_ARRAYSIZE(cSlim_JSBooleanPrototype_MethodTable);
	in_class->fJSDelayCConsObject_Boolean = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_Boolean;

	in_class->fJSDateObjectClass = (TJSObjectClass *)&cSlim_JSDateObjectClass;
	in_class->fJSDate_BindDelayCCodeObj = (TJSDelayCCodeObject *)&cSlim_JSDate_BindDelayCCodeObj;
	in_class->fJSDate_Size_BindDelayCCodeObj = SLIM_ARRAYSIZE(cSlim_JSDate_BindDelayCCodeObj);
	in_class->fJSDatePrototype_BindDelayCCodeObj = (TJSDelayCCodeObject *)&cSlim_JSDatePrototype_BindDelayCCodeObj;
	in_class->fJSDatePrototype_Size_BindDelayCCodeObj = SLIM_ARRAYSIZE(cSlim_JSDatePrototype_BindDelayCCodeObj);
	in_class->fJSDelayCConsObject_Date = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_Date;

	in_class->fJSErrorObjectClass = (TJSObjectClass *)&cSlim_JSErrorObjectClass;
	in_class->fJSErrorPrototype_BindDelayCCodeObj = (TJSDelayCCodeObject *)&cSlim_JSErrorPrototype_BindDelayCCodeObj;
	in_class->fJSErrorPrototype_Size_BindDelayCCodeObj = SLIM_ARRAYSIZE(cSlim_JSErrorPrototype_BindDelayCCodeObj);
	in_class->fJSDelayCConsObject_Error = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_Error;
	in_class->fJSDelayCConsObject_EvalError = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_EvalError;
	in_class->fJSDelayCConsObject_RangeError = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_RangeError;
	in_class->fJSDelayCConsObject_ReferenceError = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_ReferenceError;
	in_class->fJSDelayCConsObject_SyntaxError = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_SyntaxError;
	in_class->fJSDelayCConsObject_TypeError = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_TypeError;
	in_class->fJSDelayCConsObject_URIError = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_URIError;

	in_class->fJSArgumentsObjectClass = (TJSObjectClass *)&cSlim_JSArgumentsObjectClass;
	in_class->fJSDelayObject_Arguments = (TJSDelayObject *)&cSlim_JSDelayObject_Arguments;
	in_class->fJSLocalObjectClass = (TJSObjectClass *)&cSlim_JSLocalObjectClass;
	in_class->fJSLocalHashObjectClass = (TJSObjectClass *)&cSlim_JSLocalHashObjectClass;
	in_class->fJSFunctionObjectClass = (TJSObjectClass *)&cSlim_JSFunctionObjectClass;
	in_class->fJSCCodeObjectClass = (TJSObjectClass *)&cSlim_JSCCodeObjectClass;
	in_class->fJSFunctionClass_InitializeTable = (TJSCCodeTable *)&cSlim_JSFunctionClass_InitializeTable;
	in_class->fJSFunctionPrototype_DelayCCodeObjTable = (TJSDelayCCodeObject *)&cSlim_JSFunctionPrototype_DelayCCodeObjTable;
	in_class->fJSFunctionPrototype_Size_DelayCCodeObjTable = SLIM_ARRAYSIZE(cSlim_JSFunctionPrototype_DelayCCodeObjTable);
	in_class->fJSFunctionPrototype = (TJSCCodeInfo *)&cSlim_JSFunctionPrototype;

	in_class->fJSGlobalObject_BindFunction = (TJSDelayCCodeObject *)&cSlim_JSGlobalObject_BindFunction;
	in_class->fJSGlobalObject_Size_BindFunction = SLIM_ARRAYSIZE(cSlim_JSGlobalObject_BindFunction);

	in_class->fJSMathObjectClass = (TJSObjectClass *)&cSlim_JSMathObjectClass;
	in_class->fJSMathObject_BindFunction = (TJSDelayCCodeObject *)&cSlim_JSMathObject_BindFunction;
	in_class->fJSMathObject_Size_BindFunction = SLIM_ARRAYSIZE(cSlim_JSMathObject_BindFunction);
	in_class->fJSDelayObject_Math = (TJSDelayObject *)&cSlim_JSDelayObject_Math;

	in_class->fJSNumberObjectClass = (TJSObjectClass *)&cSlim_JSNumberObjectClass;
	in_class->fJSNumberPrototype_BindMethod = (TJSDelayCCodeObject *)&cSlim_JSNumberPrototype_BindMethod;
	in_class->fJSNumberPrototype_Size_BindMethod = SLIM_ARRAYSIZE(cSlim_JSNumberPrototype_BindMethod);
	in_class->fJSDelayCConsObject_Number = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_Number;

	in_class->fJSObjectObjectClass = (TJSObjectClass *)&cSlim_JSObjectObjectClass;
	in_class->fJSObjectClass_InitializeTable = (TJSCCodeTable *)&cSlim_JSObjectClass_InitializeTable;
	in_class->fJSDelayPrototype_New = (TJSDelayPrototype *)&cSlim_JSDelayPrototype_New;
	in_class->fJSObjectPrototype_BindMethod = (TJSDelayCCodeObject *)&cSlim_JSObjectPrototype_BindMethod;
	in_class->fJSObjectPrototype_Size_BindMethod = SLIM_ARRAYSIZE(cSlim_JSObjectPrototype_BindMethod);

	in_class->fJSRegExpObjectClass = (TJSObjectClass *)&cSlim_JSRegExpObjectClass;
	in_class->fJSRegExpPrototype_BindMethod = (TJSDelayCCodeObject *)&cSlim_JSRegExpPrototype_BindMethod;
	in_class->fJSRegExpPrototype_Size_BindMethod = SLIM_ARRAYSIZE(cSlim_JSRegExpPrototype_BindMethod);
	in_class->fJSDelayCConsObject_RegExp = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_RegExp;

	in_class->fJSStringObjectClass = (TJSObjectClass *)&cSlim_JSStringObjectClass;
	in_class->fJSStringConstructor_BindFunction = (TJSDelayCCodeObject *)&cSlim_JSStringConstructor_BindFunction;
	in_class->fJSStringConstructor_Size_BindFunction = SLIM_ARRAYSIZE(cSlim_JSStringConstructor_BindFunction);
	in_class->fJSStringPrototype_BindMethod = (TJSDelayCCodeObject *)&cSlim_JSStringPrototype_BindMethod;
	in_class->fJSStringPrototype_Size_BindMethod = SLIM_ARRAYSIZE(cSlim_JSStringPrototype_BindMethod);
	in_class->fJSDelayCConsObject_String = (TJSDelayCConsObject *)&cSlim_JSDelayCConsObject_String;

	in_class->fJSDormantObjectClass = (TJSObjectClass *)&cSlim_JSDormantObjectClass;
	in_class->fJSParseScript = (TJSCCodeInfo *)&cSlim_JSParseScript;
}
