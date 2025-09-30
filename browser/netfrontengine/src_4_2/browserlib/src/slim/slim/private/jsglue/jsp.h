/*
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* loom_jsclass.c */

void JS_ResetEvalCache(TJSClass *self);

/* loom_jsobj.c */

slim_bool TJSObjectSet_Initialize(TJSClass *self);
void TJSObjectSet_Finalize(TJSClass *self);
slim_bool TJSCell_BelongsToTJSClassGC(TJSCell self);
#define TJSObject_BelongsToTJSClassGC(self) TJSCell_BelongsToTJSClassGC(iTJSObject_Cell(self))

/* loom_jsclass.c */

#define JS_EnabledGCHeartBeatPeriod(self) ((self)->fGCHeartBeatPeriod >= 0)
#define JS_ScriptExecutedAfterGC(self) ((self)->fFlag & JSCLASS_FLAG_SCRIPT_EXECUTED_AFTERGC)
#define JS_SetScriptExecuted(self) ((self)->fFlag |= JSCLASS_FLAG_SCRIPT_EXECUTED_AFTERGC)
#define JS_SetRequestGCTime(self, in_now) ((self)->fRequestGCTime = (in_now) + (self)->fGCHeartBeatPeriod)
#define JSGC_CheckGCRequest(self) (((self)->fFlag & JSCLASS_FLAG_REQUEST_GC) && JSGC_ExceedGCHeadroom(self))
#define JSGC_CheckGCTimer(self, in_now) ((in_now) - (self)->fRequestGCTime >= 0)
/* loom_jscontext.c */

TJSContext TJSContextObject_Context(TJSClass *in_class, TJSObject self);
TJSObject JSContextObject_New(TJSClass *in_class, TJSContext in_context);
TJSObject TJSContextObject_ObjectPrototype(TJSClass *in_class, TJSObject self);
TJSObject TJSContextObject_FunctionPrototype(TJSClass *in_class, TJSObject self);
TJSObject TJSContextObject_FunctionProgressiveFXPrototype(TJSClass *in_class, TJSObject self);
slim_char* TJSContextObject_NameProc(TJSClass *in_class, TJSObject self);

/* loom_jsobjobj.c */

void TJSObject_ResetClass(TJSClass *in_class, TJSObject self, slim_bool in_finalize);

/* loom_jsutil.c */

jsFCellObject * jsFCellFunctionProgressiveFX__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag);
sii_int JSUtil_ConvertCharSetToSII(slim_int in_charset);

