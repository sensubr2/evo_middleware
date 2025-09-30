/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*          */
/* jsFValue */
/*          */

sii_bool
jsFValue__BooleanValueOf(jsFValue self)
{
    SII_ASSERT_MSG(sii_false, "This function should not be called.");
    return sii_false;
}

jsFValue
jsFValue__PrimitiveToNumber(jsFValue self, jsFState *in_js)
{
    SII_ASSERT_MSG(sii_false, "This function should not be called.");
    return jsFValue_ValueOfError();
}

jsFValue
jsFValue__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    SII_ASSERT_MSG(sii_false, "This function should not be called.");
    return jsFValue_ValueOfError();
}

jsFValue
jsFValue__ToObject(jsFValue self, jsFState *in_js)
{
    SII_ASSERT_MSG(sii_false, "This function should not be called.");
    return jsFValue_ValueOfError();
}

jsFValue
jsFValueNumber__PrimitiveToNumber(jsFValue self, jsFState *in_js)
{
    SII_ASSERT_MSG(sii_false, "Do not call this function for speed efficiency.");
    return jsFValue_ValueOfError();
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFValue_RawIsInteger(jsFValue self)
{
    return jsFValue_RawIsInteger_(self);
}

sii_bool
jsFValue_RawIsIntegerPositive(jsFValue self)
{
    return jsFValue_RawIsIntegerPositive_(self);
}

sii_addr_int
jsFValue_RawGetIntegerField(jsFValue self)
{
    return jsFValue_RawGetIntegerField_(self);
}

sii_int
jsFValue_RawGetInteger(jsFValue self)
{
    return jsFValue_RawGetInteger_(self);
}

sii_addr_int
jsFValue_RawConstructInteger(sii_int in_n)
{
    SII_ASSERT(SII_JS_INT_MIN <= in_n && in_n <= SII_JS_INT_MAX);
    return jsFValue_RawConstructInteger_(in_n);
}

sii_addr_int
jsFValue_RawNegInteger(jsFValue self)
{
    SII_ASSERT(jsFValue_RawGetInteger(self) != SII_JS_INT_MIN);
    return jsFValue_RawNegInteger_(self);
}

sii_addr_int
jsFValue_RawIncInteger(jsFValue self)
{
    SII_ASSERT(jsFValue_RawGetInteger(self) < SII_JS_INT_MAX);
    return jsFValue_RawIncInteger_(self);
}

sii_addr_int
jsFValue_RawDecInteger(jsFValue self)
{
    SII_ASSERT(jsFValue_RawGetInteger(self) > SII_JS_INT_MIN);
    return jsFValue_RawDecInteger_(self);
}

sii_addr_int
jsFValue_RawRShiftInteger(jsFValue self, sii_word in_un)
{
    return jsFValue_RawRShiftInteger_(self, in_un);
}

sii_addr_int
jsFValue_RawBitNotInteger(jsFValue self)
{
    return jsFValue_RawBitNotInteger_(self);
}

sii_addr_int
jsFValue_RawBitAndInteger(jsFValue in_left, jsFValue in_right)
{
    return jsFValue_RawBitAndInteger_(in_left, in_right);
}

sii_addr_int
jsFValue_RawBitOrInteger(jsFValue in_left, jsFValue in_right)
{
    return jsFValue_RawBitOrInteger_(in_left, in_right);
}

sii_addr_int
jsFValue_RawBitXorInteger(jsFValue in_left, jsFValue in_right)
{
    return jsFValue_RawBitXorInteger_(in_left, in_right);
}

sii_bool
jsFValue_RawEqualInteger(jsFValue in_left, jsFValue in_right)
{
    return jsFValue_RawEqualInteger_(in_left, in_right);
}

sii_bool
jsFValue_RawLessInteger(jsFValue in_left, jsFValue in_right)
{
    return jsFValue_RawLessInteger_(in_left, in_right);
}

sii_bool
jsFValue_RawLessEqInteger(jsFValue in_left, jsFValue in_right)
{
    return jsFValue_RawLessEqInteger_(in_left, in_right);
}

sii_bool
jsFValue_RawIsCell(jsFValue self)
{
    return jsFValue_RawIsCell_(self);
}

void *
jsFValue_RawGetCell(jsFValue self)
{
    return jsFValue_RawGetCell_(self);
}

sii_addr_int
jsFValue_RawConstructCell(void *in_cell)
{
    return jsFValue_RawConstructCell_(in_cell);
}

sii_bool
jsFValue_RawIsVarRef(jsFValue self)
{
    return jsFValue_RawIsVarRef_(self);
}

sii_addr_int
jsFValue_RawGetVarRefField(jsFValue self)
{
    return jsFValue_RawGetVarRefField_(self);
}

sii_int
jsFValue_RawGetVarRef(jsFValue self)
{
    return jsFValue_RawGetVarRef_(self);
}

sii_addr_int
jsFValue_RawConstructVarRef(sii_int in_n)
{
    return jsFValue_RawConstructVarRef_(in_n);
}

sii_bool
jsFValue_RawIsBoolean(jsFValue self)
{
    return jsFValue_RawIsBoolean_(self);
}

sii_bool
jsFValue_RawIsBooleanFalse(jsFValue self)
{
    return jsFValue_RawIsBooleanFalse_(self);
}

sii_bool
jsFValue_RawIsBooleanTrue(jsFValue self)
{
    return jsFValue_RawIsBooleanTrue_(self);
}

sii_addr_int
jsFValue_RawConstructBooleanFalse(void)
{
    return jsFValue_RawConstructBooleanFalse_();
}

sii_addr_int
jsFValue_RawConstructBooleanTrue(void)
{
    return jsFValue_RawConstructBooleanTrue_();
}

sii_bool
jsFValue_RawIsNumberSpecial(jsFValue self)
{
    return jsFValue_RawIsNumberSpecial_(self);
}

sii_bool
jsFValue_RawIsNumberNaN(jsFValue self)
{
    return jsFValue_RawIsNumberNaN_(self);
}

sii_bool
jsFValue_RawIsNumberNegativeZero(jsFValue self)
{
    return jsFValue_RawIsNumberNegativeZero_(self);
}

sii_bool
jsFValue_RawIsNumberInfinity(jsFValue self)
{
    return jsFValue_RawIsNumberInfinity_(self);
}

sii_bool
jsFValue_RawIsNumberPositiveInfinity(jsFValue self)
{
    return jsFValue_RawIsNumberPositiveInfinity_(self);
}

sii_bool
jsFValue_RawIsNumberNegativeInfinity(jsFValue self)
{
    return jsFValue_RawIsNumberNegativeInfinity_(self);
}

sii_addr_int
jsFValue_RawConstructNumberNaN(void)
{
    return jsFValue_RawConstructNumberNaN_();
}

sii_addr_int
jsFValue_RawConstructNumberNegativeZero(void)
{
    return jsFValue_RawConstructNumberNegativeZero_();
}

sii_addr_int
jsFValue_RawConstructNumberPositiveInfinity(void)
{
    return jsFValue_RawConstructNumberPositiveInfinity_();
}

sii_addr_int
jsFValue_RawConstructNumberNegativeInfinity(void)
{
    return jsFValue_RawConstructNumberNegativeInfinity_();
}

sii_bool
jsFValue_RawIsVoid(jsFValue self)
{
    return jsFValue_RawIsVoid_(self);
}

sii_addr_int
jsFValue_RawConstructVoid(void)
{
    return jsFValue_RawConstructVoid_();
}

sii_addr_int
jsFValue_RawConstructError(void)
{
    return jsFValue_RawConstructError_();
}

sii_bool
jsFValue_RawIsError(jsFValue self)
{
    return jsFValue_RawIsError_(self);
}

sii_bool
jsFValue_RawIsUndefined(jsFValue self)
{
    return jsFValue_RawIsUndefined_(self);
}

sii_addr_int
jsFValue_RawConstructUndefined(void)
{
    return jsFValue_RawConstructUndefined_();
}

sii_bool
jsFValue_RawIsNull(jsFValue self)
{
    return jsFValue_RawIsNull_(self);
}

sii_addr_int
jsFValue_RawConstructNull(void)
{
    return jsFValue_RawConstructNull_();
}

SII_ROM jsFValue_vtbl *
jsFValue_v(jsFValue self)
{
    return jsFValue_v_(self);
}

jsFValue_EType
jsFValue_Type(jsFValue self)
{
    return jsFValue_Type_(self);
}

sii_bool
jsFValue_BooleanValueOf(jsFValue self)
{
    return jsFValue_BooleanValueOf_(self);
}

jsFValue
jsFValue_PrimitiveToNumber(jsFValue self, jsFState *in_js)
{
    SII_ASSERT(jsFValue_IsPrimitive(self));
    return jsFValue_PrimitiveToNumber_(self, in_js);
}

jsFValue
jsFValue_PrimitiveToString(jsFValue self, jsFState *in_js)
{
    SII_ASSERT(jsFValue_IsPrimitive(self));
    return jsFValue_PrimitiveToString_(self, in_js);
}

jsFValue
jsFValue_ToObject(jsFValue self, jsFState *in_js)
{
    return jsFValue_ToObject_(self, in_js);
}

sii_bool
jsFValue_IsVoid(jsFValue self)
{
    return jsFValue_IsVoid_(self);
}

sii_bool
jsFValue_IsUndefined(jsFValue self)
{
    return jsFValue_IsUndefined_(self);
}

sii_bool
jsFValue_IsNull(jsFValue self)
{
    return jsFValue_IsNull_(self);
}

sii_bool
jsFValue_Failed(jsFValue self)
{
    return jsFValue_Failed_(self);
}

sii_bool
jsFValue_IsBoolean(jsFValue self)
{
    return jsFValue_IsBoolean_(self);
}

sii_bool
jsFValue_IsBooleanFalse(jsFValue self)
{
    return jsFValue_IsBooleanFalse_(self);
}

sii_bool
jsFValue_IsBooleanTrue(jsFValue self)
{
    return jsFValue_IsBooleanTrue_(self);
}

sii_bool
jsFValue_IsNumber(jsFValue self)
{
    return jsFValue_IsNumber_(self);
}

sii_bool
jsFValue_IsNumberSpecial(jsFValue self)
{
    return jsFValue_IsNumberSpecial_(self);
}

sii_bool
jsFValue_IsNumberNaN(jsFValue self)
{
    return jsFValue_IsNumberNaN_(self);
}

sii_bool
jsFValue_IsNumberNegativeZero(jsFValue self)
{
    return jsFValue_IsNumberNegativeZero_(self);
}

sii_bool
jsFValue_IsNumberInfinity(jsFValue self)
{
    return jsFValue_IsNumberInfinity_(self);
}

sii_bool
jsFValue_IsNumberPositiveInfinity(jsFValue self)
{
    return jsFValue_IsNumberPositiveInfinity_(self);
}

sii_bool
jsFValue_IsNumberNegativeInfinity(jsFValue self)
{
    return jsFValue_IsNumberNegativeInfinity_(self);
}

sii_bool
jsFValue_IsNumberInteger(jsFValue self)
{
    return jsFValue_IsNumberInteger_(self);
}

sii_bool
jsFValue_IsNumberIntegerPositive(jsFValue self)
{
    return jsFValue_IsNumberIntegerPositive_(self);
}

sii_bool
jsFValue_IsNumberDouble(jsFValue self)
{
    SII_ASSERT(SII_IF_THEN(jsFValue_IsCell(self), jsFValue_GetCell(self)->fValueType == jsFValue_Type(self)));
    return jsFValue_IsNumberDouble_(self);
}

sii_bool
jsFValue_IsArrayIndex(jsFValue self)
{
    return jsFValue_IsArrayIndex_(self);
}

sii_bool
jsFValue_IsArrayLength(jsFValue self)
{
    return jsFValue_IsArrayLength_(self);
}

sii_bool
jsFValue_IsString(jsFValue self)
{
    SII_ASSERT(SII_IF_THEN(jsFValue_IsCell(self), jsFValue_GetCell(self)->fValueType == jsFValue_Type(self)));
    return jsFValue_IsString_(self);
}

sii_bool
jsFValue_IsObject(jsFValue self)
{
    SII_ASSERT(SII_IF_THEN(jsFValue_IsCell(self), jsFValue_GetCell(self)->fValueType == jsFValue_Type(self)));
    return jsFValue_IsObject_(self);
}

sii_bool
jsFValue_IsObjectPropEnum(jsFValue self)
{
    SII_ASSERT(SII_IF_THEN(jsFValue_IsCell(self), jsFValue_GetCell(self)->fValueType == jsFValue_Type(self)));
    return jsFValue_IsObjectPropEnum_(self);
}

sii_bool
jsFValue_IsSubStringArray(jsFValue self)
{
    SII_ASSERT(SII_IF_THEN(jsFValue_IsCell(self), jsFValue_GetCell(self)->fValueType == jsFValue_Type(self)));
    return jsFValue_IsSubStringArray_(self);
}

sii_bool
jsFValue_IsJSONParser(jsFValue self)
{
    SII_ASSERT(SII_IF_THEN(jsFValue_IsCell(self), jsFValue_GetCell(self)->fValueType == jsFValue_Type(self)));
    return jsFValue_IsJSONParser_(self);
}

sii_bool
jsFValue_IsJSONStringifier(jsFValue self)
{
    SII_ASSERT(SII_IF_THEN(jsFValue_IsCell(self), jsFValue_GetCell(self)->fValueType == jsFValue_Type(self)));
    return jsFValue_IsJSONStringifier_(self);
}

sii_bool
jsFValue_IsGetterSetter(jsFValue self)
{
    SII_ASSERT(SII_IF_THEN(jsFValue_IsCell(self), jsFValue_GetCell(self)->fValueType == jsFValue_Type(self)));
    return jsFValue_IsGetterSetter_(self);
}

sii_bool
jsFValue_IsLambda(jsFValue self)
{
    SII_ASSERT(SII_IF_THEN(jsFValue_IsCell(self), jsFValue_GetCell(self)->fValueType == jsFValue_Type(self)));
    return jsFValue_IsLambda_(self);
}

sii_bool
jsFValue_IsVarRef(jsFValue self)
{
    return jsFValue_IsVarRef_(self);
}

jsFCell *
jsFValue_GetCell(jsFValue self)
{
    SII_ASSERT(jsFValue_IsCell(self));
    return jsFValue_GetCell_(self);
}

jsFCellString *
jsFValue_GetString(jsFValue self)
{
    SII_ASSERT(jsFValue_IsString(self));
    return jsFValue_GetString_(self);
}

jsFCellNumberDouble *
jsFValue_GetCellNumberDouble(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumberDouble(self));
    return jsFValue_GetCellNumberDouble_(self);
}

jsFCellLambda *
jsFValue_GetLambda(jsFValue self)
{
    SII_ASSERT(jsFValue_IsLambda(self));
    return jsFValue_GetLambda_(self);
}

jsFCellObject *
jsFValue_GetObject(jsFValue self)
{
    SII_ASSERT(jsFValue_IsObject(self));
    return jsFValue_GetObject_(self);
}

jsFCellObjectPropEnum *
jsFValue_GetObjectPropEnum(jsFValue self)
{
    SII_ASSERT(jsFValue_IsObjectPropEnum(self));
    return jsFValue_GetObjectPropEnum_(self);
}

jsFCellSubStringArray *
jsFValue_GetSubStringArray(jsFValue self)
{
    SII_ASSERT(jsFValue_IsSubStringArray(self));
    return jsFValue_GetSubStringArray_(self);
}

jsFCellJSONParser *
jsFValue_GetJSONParser(jsFValue self)
{
    SII_ASSERT(jsFValue_IsJSONParser(self));
    return jsFValue_GetJSONParser_(self);
}

jsFCellJSONStringifier *
jsFValue_GetJSONStringifier(jsFValue self)
{
    SII_ASSERT(jsFValue_IsJSONStringifier(self));
    return jsFValue_GetJSONStringifier_(self);
}

jsFCellGetterSetter *
jsFValue_GetGetterSetter(jsFValue self)
{
    SII_ASSERT(jsFValue_IsGetterSetter(self));
    return jsFValue_GetGetterSetter_(self);
}

jsFCellFunctionLambda *
jsFValue_GetFunctionLambda(jsFValue self)
{
    SII_ASSERT(jsFValue_BelongsToFunctionLambdaClass(self));
    return jsFValue_GetFunctionLambda_(self);
}

jsFCellBooleanObject *
jsFValue_GetBooleanObject(jsFValue self)
{
    SII_ASSERT(jsFValue_BelongsToBooleanClass(self));
    return jsFValue_GetBooleanObject_(self);
}

jsFCellDateObject *
jsFValue_GetDateObject(jsFValue self)
{
    SII_ASSERT(jsFValue_BelongsToDateClass(self));
    return jsFValue_GetDateObject_(self);
}

jsFCellNumberObject *
jsFValue_GetNumberObject(jsFValue self)
{
    SII_ASSERT(jsFValue_BelongsToNumberClass(self));
    return jsFValue_GetNumberObject_(self);
}

jsFCellStringObject *
jsFValue_GetStringObject(jsFValue self)
{
    SII_ASSERT(jsFValue_BelongsToStringClass(self));
    return jsFValue_GetStringObject_(self);
}

jsFCellRegExpObject *
jsFValue_GetRegExpObject(jsFValue self)
{
    SII_ASSERT(jsFValue_BelongsToRegExpClass(self));
    return jsFValue_GetRegExpObject_(self);
}

jsFCellArrayObject *
jsFValue_GetArrayObject(jsFValue self)
{
    SII_ASSERT(jsFValue_BelongsToArrayClass(self));
    return jsFValue_GetArrayObject_(self);
}

jsFCellArgument *
jsFValue_GetArgument(jsFValue self)
{
    SII_ASSERT(jsFValue_BelongsToArgumentClass(self));
    return jsFValue_GetArgument_(self);
}

sii_int
jsFValue_GetVarRef(jsFValue self)
{
    SII_ASSERT(jsFValue_IsVarRef(self));
    return jsFValue_GetVarRef_(self);
}

sii_opaque
jsFValue_GetOpaque(jsFValue self)
{
    return jsFValue_GetOpaque_(self);
}

sii_bool
jsFValue_IsPrimitive(jsFValue self)
{
    SII_ASSERT(!jsFValue_IsVoid(self));
    SII_ASSERT(!jsFValue_Failed(self));
    SII_ASSERT(!jsFValue_IsObjectPropEnum(self));
    SII_ASSERT(!jsFValue_IsLambda(self));
    SII_ASSERT(!jsFValue_IsVarRef(self));
    SII_ASSERT(!jsFValue_IsSubStringArray(self));
    SII_ASSERT(!jsFValue_IsGetterSetter(self));
    return jsFValue_IsPrimitive_(self);
}

sii_double
jsFValue_GetNumberDouble(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumberDouble(self));
    return jsFValue_GetNumberDouble_(self);
}

sii_int
jsFValue_GetNumberInteger(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumberInteger(self));
    return jsFValue_GetNumberInteger_(self);
}

sii_word
jsFValue_GetUInt32(jsFValue self)
{
    return jsFValue_GetUInt32_(self);
}

jsFValue
jsFValue_NegNumberInteger(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumberInteger(self) && jsFValue_GetNumberInteger(self) > SII_JS_INT_MIN);
    return jsFValue_NegNumberInteger_(self);
}

jsFValue
jsFValue_IncNumberInteger(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumberInteger(self) && jsFValue_GetNumberInteger(self) < SII_JS_INT_MAX);
    return jsFValue_IncNumberInteger_(self);
}

jsFValue
jsFValue_DecNumberInteger(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumberInteger(self) && jsFValue_GetNumberInteger(self) > SII_JS_INT_MIN);
    return jsFValue_DecNumberInteger_(self);
}

jsFValue
jsFValue_RShiftNumberInteger(jsFValue self, sii_word in_un)
{
    SII_ASSERT(jsFValue_IsNumberInteger(self) && in_un <= jsFState_SHIFT_MASK);
    return jsFValue_RShiftNumberInteger_(self, in_un);
}

jsFValue
jsFValue_BitNotNumberInteger(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumberInteger(self));
    return jsFValue_BitNotNumberInteger_(self);
}

jsFValue
jsFValue_BitAndNumberInteger(jsFValue in_left, jsFValue in_right)
{
    SII_ASSERT(jsFValue_IsNumberInteger(in_left) && jsFValue_IsNumberInteger(in_right));
    return jsFValue_BitAndNumberInteger_(in_left, in_right);
}

jsFValue
jsFValue_BitOrNumberInteger(jsFValue in_left, jsFValue in_right)
{
    SII_ASSERT(jsFValue_IsNumberInteger(in_left) && jsFValue_IsNumberInteger(in_right));
    return jsFValue_BitOrNumberInteger_(in_left, in_right);
}

jsFValue
jsFValue_BitXorNumberInteger(jsFValue in_left, jsFValue in_right)
{
    SII_ASSERT(jsFValue_IsNumberInteger(in_left) && jsFValue_IsNumberInteger(in_right));
    return jsFValue_BitXorNumberInteger_(in_left, in_right);
}

sii_bool
jsFValue_EqualNumberInteger(jsFValue in_left, jsFValue in_right)
{
    SII_ASSERT(jsFValue_IsNumberInteger(in_left) && jsFValue_IsNumberInteger(in_right));
    return jsFValue_EqualNumberInteger_(in_left, in_right);
}

sii_bool
jsFValue_LessNumberInteger(jsFValue in_left, jsFValue in_right)
{
    SII_ASSERT(jsFValue_IsNumberInteger(in_left) && jsFValue_IsNumberInteger(in_right));
    return jsFValue_LessNumberInteger_(in_left, in_right);
}

sii_bool
jsFValue_LessEqNumberInteger(jsFValue in_left, jsFValue in_right)
{
    SII_ASSERT(jsFValue_IsNumberInteger(in_left) && jsFValue_IsNumberInteger(in_right));
    return jsFValue_LessEqNumberInteger_(in_left, in_right);
}

sii_bool
jsFValue_EitherIsNumberZero(jsFValue in_n0, jsFValue in_n1)
{
    return jsFValue_EitherIsNumberZero_(in_n0, in_n1);
}

sii_bool
jsFValue_EitherIsNumberNaN(jsFValue in_n0, jsFValue in_n1)
{
    return jsFValue_EitherIsNumberNaN_(in_n0, in_n1);
}

sii_bool
jsFValue_EitherIsNumberInfinity(jsFValue in_n0, jsFValue in_n1)
{
    return jsFValue_EitherIsNumberInfinity_(in_n0, in_n1);
}

sii_bool
jsFValue_BothIsNumberInfinity(jsFValue in_n0, jsFValue in_n1)
{
    return jsFValue_BothIsNumberInfinity_(in_n0, in_n1);
}

sii_bool
jsFValue_IsNumberFinite(jsFValue self)
{
    return jsFValue_IsNumberFinite_(self);
}

sii_bool
jsFValue_IsNumberIdenticalSign(jsFValue in_left, jsFValue in_right)
{
    return jsFValue_IsNumberIdenticalSign_(in_left, in_right);
}

sii_bool
jsFValue_IsCell(jsFValue self)
{
    return jsFValue_IsCell_(self);
}

void
jsFValue_ContextGCMark(jsFValue self)
{
    jsFValue_ContextGCMark_(self);
}

jsFCell **
jsFValue_PGetCellField(jsFValue *self)
{
    return jsFValue_PGetCellField_(self);
}

sii_bool
jsFValue_MatchesClass(jsFValue self, SII_ROM jsFObjectClass *in_class)
{
    return jsFValue_MatchesClass_(self, in_class);
}

sii_bool
jsFValue_BelongsToClass(jsFValue self, SII_ROM jsFObjectClass *in_class)
{
    return jsFValue_BelongsToClass_(self, in_class);
}

sii_bool
jsFValue_BelongsToVariableClass(jsFValue self)
{
    return jsFValue_BelongsToVariableClass_(self);
}

sii_bool
jsFValue_BelongsToGlobalClass(jsFValue self)
{
    return jsFValue_BelongsToGlobalClass_(self);
}

sii_bool
jsFValue_BelongsToLocalClass(jsFValue self)
{
    return jsFValue_BelongsToLocalClass_(self);
}

sii_bool
jsFValue_BelongsToFunctionClass(jsFValue self)
{
    return jsFValue_BelongsToFunctionClass_(self);
}

sii_bool
jsFValue_BelongsToFunctionLambdaClass(jsFValue self)
{
    return jsFValue_BelongsToFunctionLambdaClass_(self);
}

sii_bool
jsFValue_BelongsToFunctionNativeClass(jsFValue self)
{
    return jsFValue_BelongsToFunctionNativeClass_(self);
}

sii_bool
jsFValue_BelongsToFunctionProgressiveClass(jsFValue self)
{
    return jsFValue_BelongsToFunctionProgressiveClass_(self);
}

sii_bool
jsFValue_BelongsToFunctionProgressiveFClass(jsFValue self)
{
    return jsFValue_BelongsToFunctionProgressiveFClass_(self);
}

sii_bool
jsFValue_BelongsToArgumentClass(jsFValue self)
{
    return jsFValue_BelongsToArgumentClass_(self);
}

sii_bool
jsFValue_BelongsToObjectClass(jsFValue self)
{
    return jsFValue_BelongsToObjectClass_(self);
}

sii_bool
jsFValue_BelongsToDateClass(jsFValue self)
{
    return jsFValue_BelongsToDateClass_(self);
}

sii_bool
jsFValue_BelongsToRegExpClass(jsFValue self)
{
    return jsFValue_BelongsToRegExpClass_(self);
}

sii_bool
jsFValue_BelongsToStringClass(jsFValue self)
{
    return jsFValue_BelongsToStringClass_(self);
}

sii_bool
jsFValue_BelongsToBooleanClass(jsFValue self)
{
    return jsFValue_BelongsToBooleanClass_(self);
}

sii_bool
jsFValue_BelongsToNumberClass(jsFValue self)
{
    return jsFValue_BelongsToNumberClass_(self);
}

sii_bool
jsFValue_BelongsToErrorClass(jsFValue self)
{
    return jsFValue_BelongsToErrorClass_(self);
}

sii_bool
jsFValue_BelongsToEvalErrorClass(jsFValue self)
{
    return jsFValue_BelongsToEvalErrorClass_(self);
}

sii_bool
jsFValue_BelongsToRangeErrorClass(jsFValue self)
{
    return jsFValue_BelongsToRangeErrorClass_(self);
}

sii_bool
jsFValue_BelongsToRefErrorClass(jsFValue self)
{
    return jsFValue_BelongsToRefErrorClass_(self);
}

sii_bool
jsFValue_BelongsToSyntaxErrorClass(jsFValue self)
{
    return jsFValue_BelongsToSyntaxErrorClass_(self);
}

sii_bool
jsFValue_BelongsToTypeErrorClass(jsFValue self)
{
    return jsFValue_BelongsToTypeErrorClass_(self);
}

sii_bool
jsFValue_BelongsToURIErrorClass(jsFValue self)
{
    return jsFValue_BelongsToURIErrorClass_(self);
}

sii_bool
jsFValue_BelongsToArrayClass(jsFValue self)
{
    return jsFValue_BelongsToArrayClass_(self);
}

#endif


/*              */
/* jsFValueVoid */
/*              */

#define jsFValueVoid__BooleanValueOf jsFValue__BooleanValueOf

#define jsFValueVoid__PrimitiveToNumber jsFValue__PrimitiveToNumber

#define jsFValueVoid__PrimitiveToString jsFValue__PrimitiveToString

#define jsFValueVoid__ToObject jsFValue__ToObject

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueVoid_gVTable = {
    jsFValue_TYPE_VOID,
    jsFValueVoid__BooleanValueOf,
    jsFValueVoid__PrimitiveToNumber,
    jsFValueVoid__PrimitiveToString,
    jsFValueVoid__ToObject,
};


/*               */
/* jsFValueError */
/*               */

#define jsFValueError__BooleanValueOf jsFValue__BooleanValueOf

#define jsFValueError__PrimitiveToNumber jsFValue__PrimitiveToNumber

#define jsFValueError__PrimitiveToString jsFValue__PrimitiveToString

#define jsFValueError__ToObject jsFValue__ToObject

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueError_gVTable = {
    jsFValue_TYPE_ERROR,
    jsFValueError__BooleanValueOf,
    jsFValueError__PrimitiveToNumber,
    jsFValueError__PrimitiveToString,
    jsFValueError__ToObject,
};


/*                   */
/* jsFValueUndefined */
/*                   */

static sii_bool
jsFValueUndefined__BooleanValueOf(jsFValue self)
{
    return sii_false;
}

static jsFValue
jsFValueUndefined__PrimitiveToNumber(jsFValue self, jsFState *in_js)
{
    return jsFValue_ValueOfNumberNaN();
}

static jsFValue
jsFValueUndefined__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    return jsFState_StockIdentValue(in_js, SII_VCID_JSID_undefined);
}

static jsFValue
jsFValueUndefined__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *error;

    /* 9.9 ToObject */

    error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_CannotConvertToObject, jsFState_StockIdent(in_js, SII_VCID_JSID_undefined));
    if (!error)
        return jsFValue_ValueOfError();
    jsFState_SwitchToStackModeForException(in_js);
    jsFState_PushObject(in_js, error);
    return jsFValue_ValueOfError();
}

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueUndefined_gVTable = {
    jsFValue_TYPE_UNDEFINED,
    jsFValueUndefined__BooleanValueOf,
    jsFValueUndefined__PrimitiveToNumber,
    jsFValueUndefined__PrimitiveToString,
    jsFValueUndefined__ToObject,
};


/*              */
/* jsFValueNull */
/*              */

static sii_bool
jsFValueNull__BooleanValueOf(jsFValue self)
{
    return sii_false;
}

static jsFValue
jsFValueNull__PrimitiveToNumber(jsFValue self, jsFState *in_js)
{
    return jsFValue_ValueOfNumberInteger(0);
}

static jsFValue
jsFValueNull__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    return jsFState_StockIdentValue(in_js, SII_VCID_JSID_null);
}

static jsFValue
jsFValueNull__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *error;

    /* 9.9 ToObject */

    error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_CannotConvertToObject, jsFState_StockIdent(in_js, SII_VCID_JSID_null));
    if (!error)
        return jsFValue_ValueOfError();
    jsFState_SwitchToStackModeForException(in_js);
    jsFState_PushObject(in_js, error);
    return jsFValue_ValueOfError();
}

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueNull_gVTable = {
    jsFValue_TYPE_NULL,
    jsFValueNull__BooleanValueOf,
    jsFValueNull__PrimitiveToNumber,
    jsFValueNull__PrimitiveToString,
    jsFValueNull__ToObject,
};


/*                 */
/* jsFValueBoolean */
/*                 */

/*                      */
/* jsFValueBooleanFalse */
/*                      */

static sii_bool
jsFValueBooleanFalse__BooleanValueOf(jsFValue self)
{
    SII_ASSERT_MSG(sii_false, "Do not call this function for speed efficiency.");
    return sii_false;
}

static jsFValue
jsFValueBooleanFalse__PrimitiveToNumber(jsFValue self, jsFState *in_js)
{
    return jsFValue_ValueOfNumberInteger(0);
}

static jsFValue
jsFValueBooleanFalse__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    return jsFState_StockIdentValue(in_js, SII_VCID_JSID_false);
}

static jsFValue
jsFValueBooleanFalse__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *o;

    /* 9.9 ToObject */

    SII_ASSERT(jsFValue_IsBooleanFalse(self));
    o = jsFState_NewCellBooleanObject(in_js, self);
    if (!o)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfObject(o);
}

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueBooleanFalse_gVTable = {
    jsFValue_TYPE_BOOLEAN_FALSE,
    jsFValueBooleanFalse__BooleanValueOf,
    jsFValueBooleanFalse__PrimitiveToNumber,
    jsFValueBooleanFalse__PrimitiveToString,
    jsFValueBooleanFalse__ToObject,
};

/*                     */
/* jsFValueBooleanTrue */
/*                     */

static sii_bool
jsFValueBooleanTrue__BooleanValueOf(jsFValue self)
{
    SII_ASSERT_MSG(sii_false, "Do not call this function for speed efficiency.");
    return sii_true;
}

static jsFValue
jsFValueBooleanTrue__PrimitiveToNumber(jsFValue self, jsFState *in_js)
{
    return jsFValue_ValueOfNumberInteger(1);
}

static jsFValue
jsFValueBooleanTrue__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    return jsFState_StockIdentValue(in_js, SII_VCID_JSID_true);
}

static jsFValue
jsFValueBooleanTrue__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *o;

    /* 9.9 ToObject */

    SII_ASSERT(jsFValue_IsBooleanTrue(self));
    o = jsFState_NewCellBooleanObject(in_js, self);
    if (!o)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfObject(o);
}

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueBooleanTrue_gVTable = {
    jsFValue_TYPE_BOOLEAN_TRUE,
    jsFValueBooleanTrue__BooleanValueOf,
    jsFValueBooleanTrue__PrimitiveToNumber,
    jsFValueBooleanTrue__PrimitiveToString,
    jsFValueBooleanTrue__ToObject,
};


/*                */
/* jsFValueVarRef */
/*                */

#define jsFValueVarRef__BooleanValueOf jsFValue__BooleanValueOf

#define jsFValueVarRef__PrimitiveToNumber jsFValue__PrimitiveToNumber

#define jsFValueVarRef__PrimitiveToString jsFValue__PrimitiveToString

#define jsFValueVarRef__ToObject jsFValue__ToObject

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueVarRef_gVTable = {
    jsFValue_TYPE_VARREF,
    jsFValueVarRef__BooleanValueOf,
    jsFValueVarRef__PrimitiveToNumber,
    jsFValueVarRef__PrimitiveToString,
    jsFValueVarRef__ToObject,
};


/*                */
/* jsFValueNumber */
/*                */

/*                       */
/* jsFValueNumberInteger */
/*                       */

static sii_bool
jsFValueNumberInteger__BooleanValueOf(jsFValue self)
{
    return jsFValue_GetNumberInteger(self) != 0;
}

#define jsFValueNumberInteger__PrimitiveToNumber jsFValueNumber__PrimitiveToNumber

static jsFValue
jsFValueNumberInteger__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    jsFCellString *s;
    sii_int n;

    n = jsFValue_GetNumberInteger(self);
    if (0 <= n && n < jsFGlobalStock_MAX_NUMBER_STRING) {
        s = jsFState_StockNumberString(in_js, n);
    } else {
        s = jsFState_NewCellStringN(in_js, n);
        if (!s) {
            return jsFValue_ValueOfError();
        }
    }
    return jsFValue_ValueOfString(s);
}

static jsFValue
jsFValueNumberInteger__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *o;

    /* 9.9 ToObject */

    o = jsFState_NewCellNumberObject(in_js, self);
    if (!o)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfObject(o);
}

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueNumberInteger_gVTable = {
    jsFValue_TYPE_NUMBER_INTEGER,
    jsFValueNumberInteger__BooleanValueOf,
    jsFValueNumberInteger__PrimitiveToNumber,
    jsFValueNumberInteger__PrimitiveToString,
    jsFValueNumberInteger__ToObject,
};


/*                   */
/* jsFValueNumberNaN */
/*                   */

static sii_bool
jsFValueNumberNaN__BooleanValueOf(jsFValue self)
{
    return sii_false;
}

#define jsFValueNumberNaN__PrimitiveToNumber jsFValueNumber__PrimitiveToNumber

static jsFValue
jsFValueNumberNaN__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    return jsFState_StockIdentValue(in_js, SII_VCID_JSID_NaN);
}

static jsFValue
jsFValueNumberNaN__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *o;

    /* 9.9 ToObject */

    o = jsFState_NewCellNumberObject(in_js, self);
    if (!o)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfObject(o);
}

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueNumberNaN_gVTable = {
    jsFValue_TYPE_NUMBER_NAN,
    jsFValueNumberNaN__BooleanValueOf,
    jsFValueNumberNaN__PrimitiveToNumber,
    jsFValueNumberNaN__PrimitiveToString,
    jsFValueNumberNaN__ToObject,
};


/*                            */
/* jsFValueNumberNegativeZero */
/*                            */

static sii_bool
jsFValueNumberNegativeZero__BooleanValueOf(jsFValue self)
{
    return sii_false;
}

#define jsFValueNumberNegativeZero__PrimitiveToNumber jsFValueNumber__PrimitiveToNumber

static jsFValue
jsFValueNumberNegativeZero__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    return jsFValue_ValueOfString(jsFState_StockNumberString(in_js, 0));
}

static jsFValue
jsFValueNumberNegativeZero__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *o;

    /* 9.9 ToObject */

    o = jsFState_NewCellNumberObject(in_js, self);
    if (!o)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfObject(o);
}

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueNumberNegativeZero_gVTable = {
    jsFValue_TYPE_NUMBER_NEGATIVE_ZERO,
    jsFValueNumberNegativeZero__BooleanValueOf,
    jsFValueNumberNegativeZero__PrimitiveToNumber,
    jsFValueNumberNegativeZero__PrimitiveToString,
    jsFValueNumberNegativeZero__ToObject,
};


/*                                */
/* jsFValueNumberPositiveInfinity */
/*                                */

static sii_bool
jsFValueNumberPositiveInfinity__BooleanValueOf(jsFValue self)
{
    return sii_true;
}

#define jsFValueNumberPositiveInfinity__PrimitiveToNumber jsFValueNumber__PrimitiveToNumber

static jsFValue
jsFValueNumberPositiveInfinity__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    return jsFState_StockIdentValue(in_js, SII_VCID_JSID_Infinity);
}

static jsFValue
jsFValueNumberPositiveInfinity__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *o;

    /* 9.9 ToObject */

    o = jsFState_NewCellNumberObject(in_js, self);
    if (!o)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfObject(o);
}

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueNumberPositiveInfinity_gVTable = {
    jsFValue_TYPE_NUMBER_POSITIVE_INFINITY,
    jsFValueNumberPositiveInfinity__BooleanValueOf,
    jsFValueNumberPositiveInfinity__PrimitiveToNumber,
    jsFValueNumberPositiveInfinity__PrimitiveToString,
    jsFValueNumberPositiveInfinity__ToObject,
};


/*                                */
/* jsFValueNumberNegativeInfinity */
/*                                */

static sii_bool
jsFValueNumberNegativeInfinity__BooleanValueOf(jsFValue self)
{
    return sii_true;
}

#define jsFValueNumberNegativeInfinity__PrimitiveToNumber jsFValueNumber__PrimitiveToNumber

static jsFValue
jsFValueNumberNegativeInfinity__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    return jsFState_StockIdentValue(in_js, SII_VCID_JSID_Negative_Infinity);
}

static jsFValue
jsFValueNumberNegativeInfinity__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *o;

    /* 9.9 ToObject */

    o = jsFState_NewCellNumberObject(in_js, self);
    if (!o)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfObject(o);
}

SII_PRIVATE SII_ROM jsFValue_vtbl jsFValueNumberNegativeInfinity_gVTable = {
    jsFValue_TYPE_NUMBER_NEGATIVE_INFINITY,
    jsFValueNumberNegativeInfinity__BooleanValueOf,
    jsFValueNumberNegativeInfinity__PrimitiveToNumber,
    jsFValueNumberNegativeInfinity__PrimitiveToString,
    jsFValueNumberNegativeInfinity__ToObject,
};


/*                   */
/* jsFValue's vtable */
/*                   */

SII_ROM jsFValue_vtbl * SII_ROM jsFValue_gTableOfVTable[0100] = {
    /* 000000 */    sii_nil,
    /* 000001 */    &jsFValueNumberInteger_gVTable,
    /* 000010 */    &jsFValueVarRef_gVTable,
    /* 000011 */    &jsFValueNumberInteger_gVTable,
    /* 000100 */    sii_nil,
    /* 000101 */    &jsFValueNumberInteger_gVTable,
    /* 000110 */    &jsFValueBooleanFalse_gVTable,
    /* 000111 */    &jsFValueNumberInteger_gVTable,
    /* 001000 */    sii_nil,
    /* 001001 */    &jsFValueNumberInteger_gVTable,
    /* 001010 */    &jsFValueNumberNaN_gVTable,
    /* 001011 */    &jsFValueNumberInteger_gVTable,
    /* 001100 */    sii_nil,
    /* 001101 */    &jsFValueNumberInteger_gVTable,
    /* 001110 */    &jsFValueVoid_gVTable,
    /* 001111 */    &jsFValueNumberInteger_gVTable,
    /* 010000 */    sii_nil,
    /* 010001 */    &jsFValueNumberInteger_gVTable,
    /* 010010 */    &jsFValueVarRef_gVTable,
    /* 010011 */    &jsFValueNumberInteger_gVTable,
    /* 010100 */    sii_nil,
    /* 010101 */    &jsFValueNumberInteger_gVTable,
    /* 010110 */    &jsFValueBooleanTrue_gVTable,
    /* 010111 */    &jsFValueNumberInteger_gVTable,
    /* 011000 */    sii_nil,
    /* 011001 */    &jsFValueNumberInteger_gVTable,
    /* 011010 */    &jsFValueNumberPositiveInfinity_gVTable,
    /* 011011 */    &jsFValueNumberInteger_gVTable,
    /* 011100 */    sii_nil,
    /* 011101 */    &jsFValueNumberInteger_gVTable,
    /* 011110 */    &jsFValueError_gVTable,
    /* 011111 */    &jsFValueNumberInteger_gVTable,
    /* 100000 */    sii_nil,
    /* 100001 */    &jsFValueNumberInteger_gVTable,
    /* 100010 */    &jsFValueVarRef_gVTable,
    /* 100011 */    &jsFValueNumberInteger_gVTable,
    /* 100100 */    sii_nil,
    /* 100101 */    &jsFValueNumberInteger_gVTable,
    /* 100110 */    sii_nil,    /* unused */
    /* 100111 */    &jsFValueNumberInteger_gVTable,
    /* 101000 */    sii_nil,
    /* 101001 */    &jsFValueNumberInteger_gVTable,
    /* 101010 */    &jsFValueNumberNegativeZero_gVTable,
    /* 101011 */    &jsFValueNumberInteger_gVTable,
    /* 101100 */    sii_nil,
    /* 101101 */    &jsFValueNumberInteger_gVTable,
    /* 101110 */    &jsFValueUndefined_gVTable,
    /* 101111 */    &jsFValueNumberInteger_gVTable,
    /* 110000 */    sii_nil,
    /* 110001 */    &jsFValueNumberInteger_gVTable,
    /* 110010 */    &jsFValueVarRef_gVTable,
    /* 110011 */    &jsFValueNumberInteger_gVTable,
    /* 110100 */    sii_nil,
    /* 110101 */    &jsFValueNumberInteger_gVTable,
    /* 110110 */    sii_nil,    /* unused */
    /* 110111 */    &jsFValueNumberInteger_gVTable,
    /* 111000 */    sii_nil,
    /* 111001 */    &jsFValueNumberInteger_gVTable,
    /* 111010 */    &jsFValueNumberNegativeInfinity_gVTable,
    /* 111011 */    &jsFValueNumberInteger_gVTable,
    /* 111100 */    sii_nil,
    /* 111101 */    &jsFValueNumberInteger_gVTable,
    /* 111110 */    &jsFValueNull_gVTable,
    /* 111111 */    &jsFValueNumberInteger_gVTable,
};

SII_ROM sii_addr_int jsFValue_gPropRefErrorToValueTable[3] = {
    /* FATAL */     jsFValue_RawConstructError_(),
    /* FOUND */     jsFValue_RawConstructError_(),  /* this entry is meaningless and so is not used */
    /* NOTFOUND */  jsFValue_RawConstructVoid_(),
};


/*********************************/

sii_bool
jsFValue_PrimitiveToInteger(jsFValue self, jsFState *in_js, sii_int *out_n)
{
    sii_int n;
    sii_double dbl;

    /* Preceiding ToPrimitiveHintNumber call is *REQUIRED* */
    SII_ASSERT(jsFValue_IsPrimitive(self));
    if (!jsFValue_IsNumber(self)) {
        self = jsFValue_PrimitiveToNumber(self, in_js);
        if (jsFValue_Failed(self))
            return sii_false;
    }
    if (jsFValue_IsNumberInteger(self)) {
        n = jsFValue_GetNumberInteger(self);
    } else if (jsFValue_IsNumberDouble(self)) {
        dbl = jsFValue_GetNumberDouble(self);
        if (dbl > SII_JS_INT_MAX) {
            n = SII_JS_INT_MAX;
        } else if (dbl < SII_JS_INT_MIN) {
            n = SII_JS_INT_MIN;
        } else {
            n = sii_numeric_cast(sii_int, dbl);
        }
    } else if (jsFValue_IsNumberInfinity(self)) {
        n = jsFValue_IsNumberNegative(self) ? SII_JS_INT_MIN : SII_JS_INT_MAX;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(self) || jsFValue_IsNumberNegativeZero(self));
        n = 0;
    }
    *out_n = n;
    return sii_true;
}

sii_int
jsFValue_NumberDoubleToInt32(jsFValue self)
{
    sii_double dbl;

    SII_ASSERT(jsFValue_IsNumber(self) && !jsFValue_IsNumberInteger(self));

    if (!jsFValue_IsNumberDouble(self)) { /* NaN, NegativeZero, Infinity */
        return 0;
    }

    dbl = jsFValue_GetNumberDouble(self);
    if (SII_INT_MIN <= dbl && dbl <= SII_INT_MAX) {
        /* do nothing */
    } else {
        dbl = jsFMath_fmod(dbl, SII_DBL_POW_2_32);
        if (dbl <= -1.0) {
            dbl = jsFMath_ceil(dbl);
            dbl += SII_DBL_POW_2_32;
        }
        if (dbl >= SII_DBL_POW_2_31) {
            dbl = jsFMath_floor(dbl);
            dbl -= SII_DBL_POW_2_32;
        }
        SII_ASSERT((SII_INT_MIN - 1.0) < dbl && dbl < (SII_INT_MAX + 1.0));
    }
    return sii_numeric_cast(sii_int, dbl);
}

sii_word
jsFValue_NumberDoubleToUInt32(jsFValue self)
{
    sii_double dbl;

    SII_ASSERT(jsFValue_IsNumber(self) && !jsFValue_IsNumberInteger(self));

    if (!jsFValue_IsNumberDouble(self)) { /* NaN, NegativeZero, Infinity */
        return 0;
    }

    dbl = jsFValue_GetNumberDouble(self);
    if (0.0 <= dbl && dbl <= SII_WORD_MAX) {
        /* do nothing */
    } else {
        dbl = jsFMath_fmod(dbl, SII_DBL_POW_2_32);
        if (dbl <= -1.0) {
            dbl = jsFMath_ceil(dbl);
            dbl += SII_DBL_POW_2_32;
        }
        SII_ASSERT(-1.0 < dbl && dbl < (SII_WORD_MAX + 1.0));
    }
    return sii_numeric_cast(sii_word, dbl);
}

sii_half
jsFValue_NumberDoubleToUInt16(jsFValue self)
{
    sii_double dbl;

    SII_ASSERT(jsFValue_IsNumber(self) && !jsFValue_IsNumberInteger(self));

    if (!jsFValue_IsNumberDouble(self)) { /* NaN, NegativeZero, Infinity */
        return 0;
    }

    dbl = jsFValue_GetNumberDouble(self);
    if (0.0 <= dbl && dbl <= SII_HALF_MAX) {
        /* do nothing */
    } else {
        dbl = jsFMath_fmod(dbl, SII_DBL_POW_2_16);
        if (dbl <= -1.0) {
            dbl = jsFMath_ceil(dbl);
            dbl += SII_DBL_POW_2_16;
        }
        SII_ASSERT(-1.0 < dbl && dbl < (SII_HALF_MAX + 1.0));
    }
    return sii_numeric_cast(sii_half, dbl);
}

jsFValue
jsFValue_NumberFiniteDoubleToValue(sii_double in_n, jsFState *in_js)
{
    jsFCellNumberDouble *cell;

    SII_ASSERT(in_n == in_n);         /* check NaN               */
    SII_ASSERT(in_n <= SII_DBL_MAX);  /* check Positive Infinity */
    SII_ASSERT(in_n >= -SII_DBL_MAX); /* check Negative Infinity */

    cell = jsFState_NewCellNumberDouble(in_js, in_n);
    if (!cell)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfCellNumberDouble(cell);
}

jsFValue
jsFValue_NumberDoubleToValue(sii_double in_n, jsFState *in_js)
{
    jsFCellNumberDouble *cell;

    SII_ASSERT(in_n == in_n);         /* check NaN               */

    if (in_n > SII_DBL_MAX) {
        return jsFValue_ValueOfNumberPositiveInfinity();
    } else if (in_n < -SII_DBL_MAX) {
        return jsFValue_ValueOfNumberNegativeInfinity();
    } else {
        cell = jsFState_NewCellNumberDouble(in_js, in_n);
        if (!cell)
            return jsFValue_ValueOfError();
        return jsFValue_ValueOfCellNumberDouble(cell);
    }
}

#ifdef SII_CONFIG_DEBUG

sii_int
jsFValue_NumberToInt32(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumber(self));
    return jsFValue_NumberToInt32_(self);
}

sii_word
jsFValue_NumberToUInt32(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumber(self));
    return jsFValue_NumberToUInt32_(self);
}

sii_half
jsFValue_NumberToUInt16(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumber(self));
    return jsFValue_NumberToUInt16_(self);
}

jsFValue
jsFValue_NumberLongIntToValue(sii_int in_n, jsFState *in_js)
{
    SII_ASSERT(in_n < SII_JS_INT_MIN || in_n > SII_JS_INT_MAX);
    return jsFValue_NumberLongIntToValue_(in_n, in_js);
}

jsFValue
jsFValue_NumberLongUInt32ToValue(sii_word in_un, jsFState *in_js)
{
    SII_ASSERT(in_un > SII_JS_INT_MAX);
    return jsFValue_NumberLongUInt32ToValue_(in_un, in_js);
}

jsFValue
jsFValue_NumberIntegerToValue(sii_int in_n, jsFState *in_js)
{
    return jsFValue_NumberIntegerToValue_(in_n, in_js);
}

jsFValue
jsFValue_NumberUInt32ToValue(sii_word in_un, jsFState *in_js)
{
    return jsFValue_NumberUInt32ToValue_(in_un, in_js);
}

#endif

/*                   */
/* jsFValue Operator */
/*                   */

sii_bool
jsFValue_IsNumberZero(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumber(self));
    if (jsFValue_IsNumberInteger(self) && jsFValue_EqualNumberInteger(self, jsFValue_ValueOfNumberInteger(0))) {
        return sii_true;
    } else if (jsFValue_IsNumberDouble(self) && jsFValue_GetNumberDouble(self) == 0.0) {
        return sii_true;
    } else if (jsFValue_IsNumberNegativeZero(self)) {
        return sii_true;
    }
    return sii_false; /* Note that NaN is included */
}

sii_bool
jsFValue_IsNumberNegative(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumber(self));
    if (jsFValue_IsNumberInteger(self) && jsFValue_LessNumberInteger(self, jsFValue_ValueOfNumberInteger(0))) {
        return sii_true;
    } else if (jsFValue_IsNumberDouble(self) && jsFValue_GetNumberDouble(self) < 0.0) {
        return sii_true;
    } else if (jsFValue_IsNumberNegativeZero(self)) {
        return sii_true;
    } else if (jsFValue_IsNumberNegativeInfinity(self)) {
        return sii_true;
    }
    return sii_false; /* Note that NaN is included */
}

sii_bool
jsFValue_EqualNumber(jsFValue in_left, jsFValue in_right)
{
    /* This function treats that 0, 0.0 and NegativeZero are equal according to ECMA-262 3rd 11.9.3 and 11.9.6. */

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));

    if (jsFValue_IsNumberInteger(in_left)) {
        if (jsFValue_IsNumberInteger(in_right)) {
            return jsFValue_EqualNumberInteger(in_left, in_right);
        } else if (jsFValue_IsNumberDouble(in_right)) {
            return sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(in_left)) == jsFValue_GetNumberDouble(in_right);
        }
    } else if (jsFValue_IsNumberDouble(in_left)) {
        if (jsFValue_IsNumberDouble(in_right)) {
            return jsFValue_GetNumberDouble(in_left) == jsFValue_GetNumberDouble(in_right);
        } else if (jsFValue_IsNumberInteger(in_right)) {
            return jsFValue_GetNumberDouble(in_left) == sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(in_right));
        }
    }

    if (jsFValue_IsNumberNaN(in_left)) {
        return sii_false;
    } else if (jsFValue_IsNumberPositiveInfinity(in_left)) {
        return jsFValue_IsNumberPositiveInfinity(in_right);
    } else if (jsFValue_IsNumberNegativeInfinity(in_left)) {
        return jsFValue_IsNumberNegativeInfinity(in_right);
    } else if (jsFValue_IsNumberNegativeZero(in_left)) {
        return jsFValue_IsNumberZero(in_right);
    } else {
        SII_ASSERT((jsFValue_IsNumberInteger(in_left) || jsFValue_IsNumberDouble(in_left)) && jsFValue_IsNumberSpecial(in_right));
        return jsFValue_IsNumberZero(in_left) && jsFValue_IsNumberNegativeZero(in_right);
    }
}

/* 11.8.5 The Abstract Relational Comparison Algorithm */

static sii_bool
jsFValue_CompareNumberLess(jsFValue in_left, jsFValue in_right)
{
    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    SII_ASSERT(!jsFValue_IsNumberNaN(in_left) && !jsFValue_IsNumberNaN(in_right));

    if (jsFValue_IsNumberInteger(in_left)) {
        if (jsFValue_IsNumberInteger(in_right)) {
            return jsFValue_LessNumberInteger(in_left, in_right);
        } else if (jsFValue_IsNumberDouble(in_right)) {
            return sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(in_left)) < jsFValue_GetNumberDouble(in_right);
        }
    } else if (jsFValue_IsNumberDouble(in_left)) {
        if (jsFValue_IsNumberDouble(in_right)) {
            return jsFValue_GetNumberDouble(in_left) < jsFValue_GetNumberDouble(in_right);
        } else if (jsFValue_IsNumberInteger(in_right)) {
            return jsFValue_GetNumberDouble(in_left) < sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(in_right));
        }
    }

    if (jsFValue_IsNumberPositiveInfinity(in_left)) {
        return sii_false;
    } else if (jsFValue_IsNumberNegativeInfinity(in_left)) {
        return !jsFValue_IsNumberNegativeInfinity(in_right);
    } else if (jsFValue_IsNumberNegativeZero(in_left)) {
        if (jsFValue_IsNumberZero(in_right) || jsFValue_IsNumberNegative(in_right)) {
            return sii_false;
        } else {
            return sii_true;
        }
    } else {
        SII_ASSERT((jsFValue_IsNumberInteger(in_left) || jsFValue_IsNumberDouble(in_left)) && jsFValue_IsNumberSpecial(in_right));
        if (jsFValue_IsNumberPositiveInfinity(in_right)) {
            return sii_true;
        } else if (jsFValue_IsNumberNegativeInfinity(in_right)) {
            return sii_false;
        } else {
            if (jsFValue_IsNumberZero(in_left)) {
                return sii_false;
            } else if (jsFValue_IsNumberNegative(in_left)) {
                return sii_true;
            } else {
                return sii_false;
            }
        }
    }
}

jsFValue
jsFValue_ComparePrimitiveLess(jsFValue in_left, jsFState *in_js, jsFValue in_right)
{
    if (jsFValue_IsNumberInteger(in_left) && jsFValue_IsNumberInteger(in_right)) { /* peephole optimization */
        return jsFValue_ValueOfBoolean(jsFValue_LessNumberInteger(in_left, in_right));
    } else if (jsFValue_IsString(in_left) && jsFValue_IsString(in_right)) {
        return jsFValue_ValueOfBoolean(jsFCellString_LocaleCompare(jsFValue_GetString(in_left), jsFValue_GetString(in_right)) < 0);
    } else {
        if (!jsFValue_IsNumber(in_left)) {
            in_left = jsFValue_PrimitiveToNumber(in_left, in_js);
            if (jsFValue_Failed(in_left)) {
                return jsFValue_ValueOfError();
            }
        }
        if (!jsFValue_IsNumber(in_right)) {
            in_right = jsFValue_PrimitiveToNumber(in_right, in_js);
            if (jsFValue_Failed(in_right)) {
                return jsFValue_ValueOfError();
            }
        }
        if (jsFValue_EitherIsNumberNaN(in_left, in_right)) {
            return jsFValue_ValueOfBooleanFalse();
        } else {
            return jsFValue_ValueOfBoolean(jsFValue_CompareNumberLess(in_left, in_right));
        }
    }
}

jsFValue
jsFValue_ComparePrimitiveLessEq(jsFValue in_left, jsFState *in_js, jsFValue in_right)
{
    if (jsFValue_IsNumberInteger(in_left) && jsFValue_IsNumberInteger(in_right)) { /* peephole optimization */
        return jsFValue_ValueOfBoolean(jsFValue_LessEqNumberInteger(in_left, in_right));
    } else if (jsFValue_IsString(in_left) && jsFValue_IsString(in_right)) {
        return jsFValue_ValueOfBoolean(jsFCellString_LocaleCompare(jsFValue_GetString(in_left), jsFValue_GetString(in_right)) <= 0);
    } else {
        if (!jsFValue_IsNumber(in_left)) {
            in_left = jsFValue_PrimitiveToNumber(in_left, in_js);
            if (jsFValue_Failed(in_left)) {
                return jsFValue_ValueOfError();
            }
        }
        if (!jsFValue_IsNumber(in_right)) {
            in_right = jsFValue_PrimitiveToNumber(in_right, in_js);
            if (jsFValue_Failed(in_right)) {
                return jsFValue_ValueOfError();
            }
        }
        if (jsFValue_EitherIsNumberNaN(in_left, in_right)) {
            return jsFValue_ValueOfBooleanFalse();
        } else {
            return jsFValue_ValueOfBoolean(!jsFValue_CompareNumberLess(in_right, in_left));
        }
    }
}

#ifdef SII_CONFIG_DEBUG

jsFValue
jsFValue_ValueOf(sii_addr_int in_raw_value)
{
    jsFValue v;
    jsFCellString *s;

    v.fValue = in_raw_value;
    v.d.fType = jsFValue_Type(v);
    switch (v.d.fType) {
    case jsFValue_TYPE_NUMBER_DOUBLE:
        v.d.u.n.v = jsFValue_GetNumberDouble(v);
        break;
    case jsFValue_TYPE_NUMBER_INTEGER:
        v.d.u.n.v = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
        break;
    case jsFValue_TYPE_STRING:
        s = jsFValue_GetString(v);
        v.d.u.s.tbl = sii_down_cast(jsFCellString_vtbl *, s->b.v);
        v.d.u.s.len = jsFCellString_Length(s);
        v.d.u.s.buf = jsFCellString_GetBuffer(s);
        break;
    default:
        break;
    }
    return v;
}

jsFValue
jsFValue_ValueOfOpaque_(sii_opaque in_value)
{
    jsFValue v;

    v.fValue = sii_reint_cast(sii_addr_int, in_value);
    v.d.fType = jsFValue_TYPE_OPAQUE;
    return v;
}

#endif

#ifdef SII_CONFIG_DEBUG

jsFValue
jsFValue_ValueOfNumberInteger(sii_int in_n)
{
    return jsFValue_ValueOfNumberInteger_(in_n);
}

jsFValue
jsFValue_ValueOfCell(void *in_cell)
{
    return jsFValue_ValueOfCell_(in_cell);
}

jsFValue
jsFValue_ValueOfVarRef(sii_int in_n)
{
    return jsFValue_ValueOfVarRef_(in_n);
}

jsFValue
jsFValue_ValueOfBooleanFalse(void)
{
    return jsFValue_ValueOfBooleanFalse_();
}

jsFValue
jsFValue_ValueOfBooleanTrue(void)
{
    return jsFValue_ValueOfBooleanTrue_();
}

jsFValue
jsFValue_ValueOfBoolean(sii_bool in_b)
{
    return jsFValue_ValueOfBoolean_(in_b);
}

jsFValue
jsFValue_ValueOfVoid(void)
{
    return jsFValue_ValueOfVoid_();
}

jsFValue
jsFValue_ValueOfUndefined(void)
{
    return jsFValue_ValueOfUndefined_();
}

jsFValue
jsFValue_ValueOfNull(void)
{
    return jsFValue_ValueOfNull_();
}

jsFValue
jsFValue_ValueOfOpaque(sii_opaque in_v)
{
    return jsFValue_ValueOfOpaque_(in_v);
}

jsFValue
jsFValue_ValueOfError(void)
{
    return jsFValue_ValueOfError_();
}

jsFValue
jsFValue_ValueOfString(jsFCellString *in_cell)
{
    return jsFValue_ValueOfString_(in_cell);
}

jsFValue
jsFValue_ValueOfCellNumberDouble(jsFCellNumberDouble *in_cell)
{
    return jsFValue_ValueOfCellNumberDouble_(in_cell);
}

jsFValue
jsFValue_ValueOfLambda(jsFCellLambda *in_cell)
{
    return jsFValue_ValueOfLambda_(in_cell);
}

jsFValue
jsFValue_ValueOfObject(jsFCellObject *in_cell)
{
    return jsFValue_ValueOfObject_(in_cell);
}

jsFValue
jsFValue_ValueOfObjectPropEnum(jsFCellObjectPropEnum *in_cell)
{
    return jsFValue_ValueOfObjectPropEnum_(in_cell);
}

jsFValue
jsFValue_ValueOfSubStringArray(jsFCellSubStringArray *in_cell)
{
    return jsFValue_ValueOfSubStringArray_(in_cell);
}

jsFValue
jsFValue_ValueOfJSONParser(jsFCellJSONParser *in_cell)
{
    return jsFValue_ValueOfJSONParser_(in_cell);
}

jsFValue
jsFValue_ValueOfJSONStringifier(jsFCellJSONStringifier *in_cell)
{
    return jsFValue_ValueOfJSONStringifier_(in_cell);
}

jsFValue
jsFValue_ValueOfGetterSetter(jsFCellGetterSetter *in_cell)
{
    return jsFValue_ValueOfGetterSetter_(in_cell);
}

jsFValue
jsFValue_ValueOfNumberNaN(void)
{
    return jsFValue_ValueOfNumberNaN_();
}

jsFValue
jsFValue_ValueOfNumberNegativeZero(void)
{
    return jsFValue_ValueOfNumberNegativeZero_();
}

jsFValue
jsFValue_ValueOfNumberPositiveInfinity(void)
{
    return jsFValue_ValueOfNumberPositiveInfinity_();
}

jsFValue
jsFValue_ValueOfNumberNegativeInfinity(void)
{
    return jsFValue_ValueOfNumberNegativeInfinity_();
}

#endif

#ifdef SII_CONFIG_DEBUG

jsFValue
jsFValue_PropRefErrorToValue(jsFPropertyRef_EError in_error)
{
    SII_ASSERT(in_error != jsFPropertyRef_E_FOUND);
    return jsFValue_PropRefErrorToValue_(in_error);
}

#endif

#ifdef SII_CONFIG_DEBUG

void
jsFValue_DebugDump(jsFValue self)
{
    switch (self.d.fType) {
    case jsFValue_TYPE_VOID:
        SII_DPW(("void"));
        break;
    case jsFValue_TYPE_UNDEFINED:
        SII_DPW(("undefined"));
        break;
    case jsFValue_TYPE_NULL:
        SII_DPW(("null"));
        break;
    case jsFValue_TYPE_ERROR:
        SII_DPW(("error"));
        break;
    case jsFValue_TYPE_BOOLEAN_FALSE:
        SII_DPW(("%s", "false"));
        break;
    case jsFValue_TYPE_BOOLEAN_TRUE:
        SII_DPW(("%s", "true"));
        break;
    case jsFValue_TYPE_NUMBER_DOUBLE:
        SII_DPW(("%g", jsFValue_GetNumberDouble(self)));
        break;
    case jsFValue_TYPE_NUMBER_INTEGER:
        SII_DPW(("%d", jsFValue_GetNumberInteger(self)));
        break;
    case jsFValue_TYPE_NUMBER_NAN:
        SII_DPW(("NaN"));
        break;
    case jsFValue_TYPE_NUMBER_NEGATIVE_ZERO:
        SII_DPW(("-0"));
        break;
    case jsFValue_TYPE_NUMBER_POSITIVE_INFINITY:
        SII_DPW(("Infty"));
        break;
    case jsFValue_TYPE_NUMBER_NEGATIVE_INFINITY:
        SII_DPW(("-Infty"));
        break;
    case jsFValue_TYPE_STRING:
        SII_DPW(("\"%.*w\"", jsFCellString_Length(jsFValue_GetString(self)), jsFCellString_GetBuffer(jsFValue_GetString(self))));
        break;
    case jsFValue_TYPE_OBJECT:
        SII_DPW(("[object %w %08X]", jsFCellObject_v(jsFValue_GetObject(self))->objectClass->fClassName, jsFValue_GetObject(self)));
        break;
    case jsFValue_TYPE_OBJECTPROPENUM:
        SII_DPW(("PropEnum"));
        break;
    case jsFValue_TYPE_LAMBDA:
        SII_DPW(("Lambda"));
        break;
    case jsFValue_TYPE_VARREF:
        SII_DPW(("VarRef"));
        break;
    case jsFValue_TYPE_SUBSTRINGARRAY:
        SII_DPW(("SubStringArray"));
        break;
    case jsFValue_TYPE_GETTERSETTER:
        SII_DPW(("GetterSetter"));
        break;
#ifdef SII_CONFIG_LOOM
    case jsFValue_TYPE_CONTEXT:
        SII_DPW(("Context"));
        break;
#endif
    case jsFValue_TYPE_OPAQUE:
        SII_DPW(("Opaque %08X %d", jsFValue_GetOpaque(self), jsFValue_GetOpaque(self)));
        break;
    default:
        SII_ASSERT(sii_false);
        break;
    }
}

sii_bool
jsFValue_IsValidInternalValue(jsFValue self)
{
    if (jsFValue_IsValidJSValue(self))
        return sii_true;
    if (jsFValue_IsObjectPropEnum(self))
        return sii_true;
    if (jsFValue_IsSubStringArray(self))
        return sii_true;
    if (jsFValue_IsVoid(self))
        return sii_true;
    jsFValue_DebugDump(self);
    return sii_false;
}

sii_bool
jsFValue_IsValidJSValue(jsFValue self)
{
    /* 8.1 The Undefined Type   */
    /* 8.2 The Null Type        */
    /* 8.3 The Boolean Type     */
    if (jsFValue_IsUndefined(self))
        return sii_true;
    if (jsFValue_IsNull(self))
        return sii_true;
    if (jsFValue_IsBoolean(self))
        return sii_true;
    /* 8.4 The String Type      */
    if (jsFValue_IsString(self))
        return sii_true;
    /* 8.5 The Number Type      */
    if (jsFValue_IsNumber(self))
        return sii_true;
    /* 8.6 The Object Type      */
    if (jsFValue_IsObject(self)) {
        /* 15.1 The Global Object   */
        if (jsFValue_BelongsToGlobalClass(self))
            return sii_true;
        /* 15.2 Object Objects      */
        if (jsFValue_BelongsToObjectClass(self))
            return sii_true;
        if (jsFValue_BelongsToArgumentClass(self))
            return sii_true;
        /* 15.3 Function Objects    */
        if (jsFValue_BelongsToFunctionClass(self))
            return sii_true;
        /* 15.4 Array Objects       */
        if (jsFValue_BelongsToArrayClass(self))
            return sii_true;
        /* 15.5 String Objects      */
        if (jsFValue_BelongsToStringClass(self))
            return sii_true;
        /* 15.6 Boolean Objects     */
        if (jsFValue_BelongsToBooleanClass(self))
            return sii_true;
        /* 15.7 Number Objects      */
        if (jsFValue_BelongsToNumberClass(self))
            return sii_true;
        /* 15.8 The Math Object     */
        /* 15.9 Date Objects        */
        if (jsFValue_BelongsToDateClass(self))
            return sii_true;
        /* 15.10 RegExp (Regular Expression) Objects    */
        if (jsFValue_BelongsToRegExpClass(self))
            return sii_true;
        /* 15.11 Error Objects      */
        if (jsFValue_BelongsToErrorClass(self))
            return sii_true;

        /* others                   */
        if (jsFValue_BelongsToClass(self, &jsFCellObject_gClass))
            return sii_true;
    }
    return sii_false;
}

#endif
