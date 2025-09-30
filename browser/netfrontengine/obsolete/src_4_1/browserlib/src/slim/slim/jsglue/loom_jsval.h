/*
	loom_jsval.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_VAL_H
#define LOOM_JS_VAL_H

SLIM_BEGIN_C_LINKAGE

struct TJSValue_Base_ {
	slim_int fType;
};
typedef struct TJSValue_Base_ TJSValue_Base;
struct TJSValue_Object_ {
	slim_int fType;
	TJSClass *fClass;
	TJSObject fObject;
};
typedef struct TJSValue_Object_ TJSValue_Object;
struct TJSValue_CCode_ {
	slim_int fType;
	TJSCCodeInfo *fCCodeInfo;
	slim_opaque fPreCheckData;
	TJSObject fContextObject;
};
typedef struct TJSValue_CCode_ TJSValue_CCode;
struct TJSValue_Intpair_ {
	slim_int fType;
	slim_int fInt1;
	slim_int fInt2;
	slim_int fInt3;
};
typedef struct TJSValue_Intpair_ TJSValue_Intpair;
struct TJSValue_UData_ {
	slim_int fType;
	slim_opaque fUserData;
	slim_opaque fUserData2;
};
typedef struct TJSValue_UData_ TJSValue_UData;
union TJSValue_ {
	TJSValue_Base uBase;
	TJSValue_Object uObject;
	TJSValue_CCode uCCode;
    TJSValue_Intpair uIntpair;
	TJSValue_UData uUserData;
};

union TJSToken_ { /* for debug */
	TJSValue_Base uBase;
};

/* TJSValue */
/* void TJSValue_Delete(TJSValue *self); */ /* be obsolete */
/* void TJSValue_DeleteNTS(TJSValue *self); */ /* be obsolete */
/* TJSObject TJSValue_FObj(TJSValue *self); */ /* be obsolete */
/* TJSString TJSValue_MakeString(TJSValue *self); */ /* be obsolete */
/* TJSObject TJSValue_Obj(TJSValue *self); */ /* be obsolete */
/* void TJSValue_SetNTS(TJSValue *self, TJSString in_js); */ /* be obsolete */
/* void TJSValue_SetTime(TJSValue *self, slim_bool in_bool, slim_time *in_time, TJSContext in_cxt); */ /* be obsolete */
/* slim_bool TJSValue_ToBoolean(TJSValue *self); */ /* be obsolete */
/* slim_double TJSValue_ToDouble(TJSValue *self); */ /* be obsolete */
/* slim_int TJSValue_ToInt32(TJSValue *self, TJSContext in_cxt); */ /* be obsolete */
/* void TJSValue_ToNumber(TJSValue *self, TJSContext in_cxt, TJSValue *out_value); */ /* be obsolete */
/* TJSString TJSValue_ToString(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_Use(TJSValue *self, TJSValue *out_item); */ /* be obsolete */
/* slim_bool TJSValue_IsBool(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_IsFalse(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_IsFinite(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_IsInt(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_IsNull(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_IsNumber(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_IsObj(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_IsString(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_IsTrue(TJSValue *self); */ /* be obsolete */
/* slim_bool TJSValue_IsUndefined(TJSValue *self); */ /* be obsolete */
/* slim_int TJSValue_Int(TJSValue *self); */ /* be obsolete */
/* TJSString TJSValue_JS(TJSValue *self); */ /* be obsolete */
/* TJSClass* TJSValue_ObjClass(TJSValue *self); */ /* be obsolete */
/* void TJSValue_SetBool(TJSValue *self, slim_bool in_bool); */ /* be obsolete */
/* void TJSValue_SetDouble(TJSValue *self, slim_double in_dbl); */ /* be obsolete */
/* void TJSValue_SetInt(TJSValue *self, slim_int in_int); */ /* be obsolete */
/* void TJSValue_SetJS(TJSValue *self, TJSString in_js); */ /* be obsolete */
/* void TJSValue_SetNull(TJSValue *self); */ /* be obsolete */
/* void TJSValue_SetObj(TJSValue *self, TJSClass *in_class, TJSObject in_obj); */ /* be obsolete */
/* void TJSValue_SetUndefined(TJSValue *self); */ /* be obsolete */
/* slim_int TJSValue_Type(TJSValue *self); */ /* be obsolete */

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_VAL_H */
