/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_JS_H
#define SII_JS_H

/* {{{ #include directives */
#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_STRING_H
#include <sii/string.h>
#endif
#ifndef SII_DATETIME_H
#include <sii/datetime.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif
#ifndef SII_JSRE_H
#include <sii/jsre.h>
#endif
#ifndef SII_VOCAB_JSID_H
#include <sii/vocab_jsid.h>
#endif
#ifndef SII_JS_BASE_H
#include <sii/js_base.h>
#endif

#ifndef SII_JS_MATH_H
#include <sii/jsmath.h>
#endif
#ifndef SII_JS_UTIL_H
#include <sii/jsutil.h>
#endif
#ifndef SII_VOCAB_JSERRMSGID_H
#include <sii/vocab_jserrmsgid.h>
#endif
#ifdef SII_CONFIG_JS_USE_JIT
#include <sii/jasm.h>
#endif
#ifdef SII_CONFIG_LOOM
#ifndef SII_LOOM_CONFIG_H
#include <sii/loom_config.h>
#endif
#endif

/* }}} */

SII_BEGIN_C_LINKAGE

/* config */

#define SII_CONFIG_JS_USE_CONTEXTGC
#ifdef SLIM_CONFIG_LOOM_DEBUG
	#define SII_CONFIG_JS_DEBUG
#endif
#ifdef __GNUC__
#define SII_CONFIG_JS_USE_DIRECT_THREDING
#endif

#ifdef SII_CONFIG_DEBUG
#define SII_CONFIG_JS_TEMP_GC_DEBUG_
#endif

#ifdef SII_CONFIG_USE_INLINE
#ifdef SII_CONFIG_WIN32
#define SII_INLINE __forceinline
#else
#define SII_INLINE __inline__
#endif
#else
#define SII_INLINE
#endif

#ifdef SII_CONFIG_JS_MAXPROGRESS
#define SII_JS_MAXPROGRESS SII_CONFIG_JS_MAXPROGRESS
#else
#ifdef SII_CONFIG_DEBUG
#define SII_JS_MAXPROGRESS 100
#else
#define SII_JS_MAXPROGRESS SII_INT_MAX
#endif
#endif

/* util macro */

#ifdef SII_CONFIG_DEBUG
#define SII_DR(d, r) d
#else
#define SII_DR(d, r) r
#endif

/* value */

#define SII_JS_INT_BITS 31
#define SII_JS_INT_MAX ((1 << (SII_JS_INT_BITS - 1)) - 1)
#define SII_JS_INT_MIN (~SII_JS_INT_MAX)

struct jsFValue_vtbl_ {
    jsFValue_EType type;
    sii_bool (*booleanValueOf)(jsFValue self);
    jsFValue (*primitiveToNumber)(jsFValue self, jsFState *in_js);
    jsFValue (*primitiveToString)(jsFValue self, jsFState *in_js);
    jsFValue (*toObject)(jsFValue self, jsFState *in_js);
};
typedef struct jsFValue_vtbl_ jsFValue_vtbl;

#ifdef SII_CONFIG_DEBUG
#define jsFValue_RawValue(self) ((self).fValue)
#else
#define jsFValue_RawValue(self) (self)
#endif
/* ...xxxx1 -- 31 bit integer */
#define jsFValue_RawIsInteger_(self) ((jsFValue_RawValue(self) & 1) == 1)
#define jsFValue_RawIsIntegerPositive_(self) ((jsFValue_RawValue(self) & (1 | (1 << SII_JS_INT_BITS))) == 1)
#define jsFValue_RawGetIntegerField_(self) (jsFValue_RawValue(self) & ~(sii_addr_int)1)
#define jsFValue_RawGetInteger_(self) (jsFValue_RawGetIntegerField(self) >> 1)
#define jsFValue_RawConstructInteger_(n) (((n) << 1) | 1)
#define jsFValue_RawNegInteger_(self) (-jsFValue_RawValue(self) + (1 << 1))
#define jsFValue_RawIncInteger_(self) (jsFValue_RawValue(self) + (1 << 1))
#define jsFValue_RawDecInteger_(self) (jsFValue_RawValue(self) - (1 << 1))
#define jsFValue_RawRShiftInteger_(self, un) ((jsFValue_RawValue(self) >> (un)) | 1)
#define jsFValue_RawBitNotInteger_(self) ((~jsFValue_RawValue(self)) | 1)
#define jsFValue_RawBitAndInteger_(left, right) (jsFValue_RawValue(left) & jsFValue_RawValue(right))
#define jsFValue_RawBitOrInteger_(left, right) (jsFValue_RawValue(left) | jsFValue_RawValue(right))
#define jsFValue_RawBitXorInteger_(left, right) ((jsFValue_RawValue(left) ^ jsFValue_RawValue(right)) | 1)
#define jsFValue_RawEqualInteger_(left, right) (jsFValue_RawValue(left) == jsFValue_RawValue(right))
#define jsFValue_RawLessInteger_(left, right) (jsFValue_RawValue(left) < jsFValue_RawValue(right))
#define jsFValue_RawLessEqInteger_(left, right) (jsFValue_RawValue(left) <= jsFValue_RawValue(right))
/* ...xxx00 -- cell address */
#define jsFValue_RawIsCell_(self) ((jsFValue_RawValue(self) & 3) == 0)
#define jsFValue_RawGetCell_(self) ((void *)jsFValue_RawValue(self))
#define jsFValue_RawConstructCell_(cell) sii_reint_cast(sii_addr_int, (cell))
/* ....xx10 -- others (xx holds subtype) */
/*     (if you want to add a new type, change the pattern to xx010) */
/* ..xx0010 -- varref value */
#define jsFValue_RawIsVarRef_(self) ((jsFValue_RawValue(self) & 017) == 2)
#define jsFValue_RawGetVarRefField_(self) (jsFValue_RawValue(self) & ~(sii_addr_int)017)
#define jsFValue_RawGetVarRef_(self) (jsFValue_RawGetVarRefField(self) >> 4)
#define jsFValue_RawConstructVarRef_(n) (((n) << 4) | 2)
/* ...x0110 -- boolean */
#define jsFValue_RawIsBoolean_(self) ((jsFValue_RawValue(self) & 017) == 6)
#define jsFValue_RawIsBooleanFalse_(self) (jsFValue_RawValue(self) == 6)
#define jsFValue_RawIsBooleanTrue_(self) (jsFValue_RawValue(self) == 026)
#define jsFValue_RawConstructBooleanFalse_() 6
#define jsFValue_RawConstructBooleanTrue_() 026
/* ..xx1010 -- special number */
#define jsFValue_RawIsNumberSpecial_(self) ((jsFValue_RawValue(self) & 017) == 012)
#define jsFValue_RawIsNumberNaN_(self) (jsFValue_RawValue(self) == 012)
#define jsFValue_RawIsNumberNegativeZero_(self) (jsFValue_RawValue(self) == 052)
#define jsFValue_RawIsNumberInfinity_(self) ((jsFValue_RawValue(self) & 037) == 032)
#define jsFValue_RawIsNumberPositiveInfinity_(self) (jsFValue_RawValue(self) == 032)
#define jsFValue_RawIsNumberNegativeInfinity_(self) (jsFValue_RawValue(self) == 072)
#define jsFValue_RawConstructNumberNaN_() 012
#define jsFValue_RawConstructNumberNegativeZero_() 052
#define jsFValue_RawConstructNumberPositiveInfinity_() 032
#define jsFValue_RawConstructNumberNegativeInfinity_() 072
/* ..xx1110 -- unary types */
/* ..001110 -- void */
#define jsFValue_RawIsVoid_(self) (jsFValue_RawValue(self) == 016)
#define jsFValue_RawConstructVoid_() 016
/* ..011110 -- error */
#define jsFValue_RawIsError_(self) (jsFValue_RawValue(self) == 036)
#define jsFValue_RawConstructError_() 036
/* ..101110 -- undefined */
#define jsFValue_RawIsUndefined_(self) (jsFValue_RawValue(self) == 056)
#define jsFValue_RawConstructUndefined_() 056
/* ..111110 -- null */
#define jsFValue_RawIsNull_(self) (jsFValue_RawValue(self) == 076)
#define jsFValue_RawConstructNull_() 076

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_RawIsInteger(jsFValue self);
sii_bool jsFValue_RawIsIntegerPositive(jsFValue self);
sii_addr_int jsFValue_RawGetIntegerField(jsFValue self);
sii_int jsFValue_RawGetInteger(jsFValue self);
sii_addr_int jsFValue_RawConstructInteger(sii_int in_n);
sii_addr_int jsFValue_RawNegInteger(jsFValue self);
sii_addr_int jsFValue_RawIncInteger(jsFValue self);
sii_addr_int jsFValue_RawDecInteger(jsFValue self);
sii_addr_int jsFValue_RawRShiftInteger(jsFValue self, sii_word in_un);
sii_addr_int jsFValue_RawBitNotInteger(jsFValue self);
sii_addr_int jsFValue_RawBitAndInteger(jsFValue in_left, jsFValue in_right);
sii_addr_int jsFValue_RawBitOrInteger(jsFValue in_left, jsFValue in_right);
sii_addr_int jsFValue_RawBitXorInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_RawEqualInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_RawLessInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_RawLessEqInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_RawIsCell(jsFValue self);
void *jsFValue_RawGetCell(jsFValue self);
sii_addr_int jsFValue_RawConstructCell(void *in_cell);
sii_bool jsFValue_RawIsVarRef(jsFValue self);
sii_addr_int jsFValue_RawGetVarRefField(jsFValue self);
sii_int jsFValue_RawGetVarRef(jsFValue self);
sii_addr_int jsFValue_RawConstructVarRef(sii_int in_n);
sii_bool jsFValue_RawIsBoolean(jsFValue self);
sii_bool jsFValue_RawIsBooleanFalse(jsFValue self);
sii_bool jsFValue_RawIsBooleanTrue(jsFValue self);
sii_addr_int jsFValue_RawConstructBooleanFalse(void);
sii_addr_int jsFValue_RawConstructBooleanTrue(void);
sii_bool jsFValue_RawIsNumberSpecial(jsFValue self);
sii_bool jsFValue_RawIsNumberNaN(jsFValue self);
sii_bool jsFValue_RawIsNumberNegativeZero(jsFValue self);
sii_bool jsFValue_RawIsNumberInfinity(jsFValue self);
sii_bool jsFValue_RawIsNumberPositiveInfinity(jsFValue self);
sii_bool jsFValue_RawIsNumberNegativeInfinity(jsFValue self);
sii_addr_int jsFValue_RawConstructNumberNaN(void);
sii_addr_int jsFValue_RawConstructNumberNegativeZero(void);
sii_addr_int jsFValue_RawConstructNumberPositiveInfinity(void);
sii_addr_int jsFValue_RawConstructNumberNegativeInfinity(void);
sii_bool jsFValue_RawIsVoid(jsFValue self);
sii_addr_int jsFValue_RawConstructVoid(void);
sii_bool jsFValue_RawIsError(jsFValue self);
sii_addr_int jsFValue_RawConstructError(void);
sii_bool jsFValue_RawIsUndefined(jsFValue self);
sii_addr_int jsFValue_RawConstructUndefined(void);
sii_bool jsFValue_RawIsNull(jsFValue self);
sii_addr_int jsFValue_RawConstructNull(void);
#else
#define jsFValue_RawIsInteger(self) jsFValue_RawIsInteger_(self)
#define jsFValue_RawIsIntegerPositive(self) jsFValue_RawIsIntegerPositive_(self)
#define jsFValue_RawGetIntegerField(self) jsFValue_RawGetIntegerField_(self)
#define jsFValue_RawGetInteger(self) jsFValue_RawGetInteger_(self)
#define jsFValue_RawConstructInteger(n) jsFValue_RawConstructInteger_(n)
#define jsFValue_RawNegInteger(self) jsFValue_RawNegInteger_(self)
#define jsFValue_RawIncInteger(self) jsFValue_RawIncInteger_(self)
#define jsFValue_RawDecInteger(self) jsFValue_RawDecInteger_(self)
#define jsFValue_RawRShiftInteger(self, un) jsFValue_RawRShiftInteger_(self, un)
#define jsFValue_RawBitNotInteger(self) jsFValue_RawBitNotInteger_(self)
#define jsFValue_RawBitAndInteger(left, right) jsFValue_RawBitAndInteger_(left, right)
#define jsFValue_RawBitOrInteger(left, right) jsFValue_RawBitOrInteger_(left, right)
#define jsFValue_RawBitXorInteger(left, right) jsFValue_RawBitXorInteger_(left, right)
#define jsFValue_RawEqualInteger(left, right) jsFValue_RawEqualInteger_(left, right)
#define jsFValue_RawLessInteger(left, right) jsFValue_RawLessInteger_(left, right)
#define jsFValue_RawLessEqInteger(left, right) jsFValue_RawLessEqInteger_(left, right)
#define jsFValue_RawIsCell(self) jsFValue_RawIsCell_(self)
#define jsFValue_RawGetCell(self) jsFValue_RawGetCell_(self)
#define jsFValue_RawConstructCell(cell) jsFValue_RawConstructCell_(cell)
#define jsFValue_RawIsVarRef(self) jsFValue_RawIsVarRef_(self)
#define jsFValue_RawGetVarRefField(self) jsFValue_RawGetVarRefField_(self)
#define jsFValue_RawGetVarRef(self) jsFValue_RawGetVarRef_(self)
#define jsFValue_RawConstructVarRef(n) jsFValue_RawConstructVarRef_(n)
#define jsFValue_RawIsBoolean(self) jsFValue_RawIsBoolean_(self)
#define jsFValue_RawIsBooleanFalse(self) jsFValue_RawIsBooleanFalse_(self)
#define jsFValue_RawIsBooleanTrue(self) jsFValue_RawIsBooleanTrue_(self)
#define jsFValue_RawConstructBooleanFalse() jsFValue_RawConstructBooleanFalse_()
#define jsFValue_RawConstructBooleanTrue() jsFValue_RawConstructBooleanTrue_()
#define jsFValue_RawIsNumberSpecial(self) jsFValue_RawIsNumberSpecial_(self)
#define jsFValue_RawIsNumberNaN(self) jsFValue_RawIsNumberNaN_(self)
#define jsFValue_RawIsNumberNegativeZero(self) jsFValue_RawIsNumberNegativeZero_(self)
#define jsFValue_RawIsNumberInfinity(self) jsFValue_RawIsNumberInfinity_(self)
#define jsFValue_RawIsNumberPositiveInfinity(self) jsFValue_RawIsNumberPositiveInfinity_(self)
#define jsFValue_RawIsNumberNegativeInfinity(self) jsFValue_RawIsNumberNegativeInfinity_(self)
#define jsFValue_RawConstructNumberNaN() jsFValue_RawConstructNumberNaN_()
#define jsFValue_RawConstructNumberNegativeZero() jsFValue_RawConstructNumberNegativeZero_()
#define jsFValue_RawConstructNumberPositiveInfinity() jsFValue_RawConstructNumberPositiveInfinity_()
#define jsFValue_RawConstructNumberNegativeInfinity() jsFValue_RawConstructNumberNegativeInfinity_()
#define jsFValue_RawIsVoid(self) jsFValue_RawIsVoid_(self)
#define jsFValue_RawConstructVoid() jsFValue_RawConstructVoid_()
#define jsFValue_RawIsError(self) jsFValue_RawIsError_(self)
#define jsFValue_RawConstructError() jsFValue_RawConstructError_()
#define jsFValue_RawIsUndefined(self) jsFValue_RawIsUndefined_(self)
#define jsFValue_RawConstructUndefined() jsFValue_RawConstructUndefined_()
#define jsFValue_RawIsNull(self) jsFValue_RawIsNull_(self)
#define jsFValue_RawConstructNull() jsFValue_RawConstructNull_()
#endif

/* }}} */

#define jsFValue_GetCell_(self) sii_down_cast(jsFCell *, jsFValue_RawGetCell(self))
#define jsFValue_GetVarRef_(self) jsFValue_RawGetVarRef(self)
#define jsFValue_GetOpaque_(self) sii_reint_cast(sii_opaque, jsFValue_RawGetCell(self))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFCell *jsFValue_GetCell(jsFValue self);
sii_int jsFValue_GetVarRef(jsFValue self);
sii_opaque jsFValue_GetOpaque(jsFValue self);
#else
#define jsFValue_GetCell(self) jsFValue_GetCell_(self)
#define jsFValue_GetVarRef(self) jsFValue_GetVarRef_(self)
#define jsFValue_GetOpaque(self) jsFValue_GetOpaque_(self)
#endif
/* }}} */

#define jsFValue_IsCell_(self) jsFValue_RawIsCell(self)
#define jsFValue_IsVarRef_(self) jsFValue_RawIsVarRef(self)
#define jsFValue_IsBoolean_(self) jsFValue_RawIsBoolean(self)
#define jsFValue_IsBooleanFalse_(self) jsFValue_RawIsBooleanFalse(self)
#define jsFValue_IsBooleanTrue_(self) jsFValue_RawIsBooleanTrue(self)
#define jsFValue_IsVoid_(self) jsFValue_RawIsVoid(self)
#define jsFValue_Failed_(self) jsFValue_RawIsError(self)
#define jsFValue_IsUndefined_(self) jsFValue_RawIsUndefined(self)
#define jsFValue_IsNull_(self) jsFValue_RawIsNull(self)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_IsCell(jsFValue self);
sii_bool jsFValue_IsVarRef(jsFValue self);
sii_bool jsFValue_IsBoolean(jsFValue self);
sii_bool jsFValue_IsBooleanFalse(jsFValue self);
sii_bool jsFValue_IsBooleanTrue(jsFValue self);
sii_bool jsFValue_IsVoid(jsFValue self);
sii_bool jsFValue_IsUndefined(jsFValue self);
sii_bool jsFValue_IsNull(jsFValue self);
sii_bool jsFValue_Failed(jsFValue self);
#else
#define jsFValue_IsCell(self) jsFValue_IsCell_(self)
#define jsFValue_IsVarRef(self) jsFValue_IsVarRef_(self)
#define jsFValue_IsBoolean(self) jsFValue_IsBoolean_(self)
#define jsFValue_IsBooleanFalse(self) jsFValue_IsBooleanFalse_(self)
#define jsFValue_IsBooleanTrue(self) jsFValue_IsBooleanTrue_(self)
#define jsFValue_IsVoid(self) jsFValue_IsVoid_(self)
#define jsFValue_IsUndefined(self) jsFValue_IsUndefined_(self)
#define jsFValue_IsNull(self) jsFValue_IsNull_(self)
#define jsFValue_Failed(self) jsFValue_Failed_(self)
#endif
/* }}} */

extern SII_ROM jsFValue_vtbl * SII_ROM jsFValue_gTableOfVTable[0100];

#define jsFValue_v_(self) (jsFValue_IsCell(self) ? &jsFValue_GetCell(self)->v->b : jsFValue_gTableOfVTable[jsFValue_RawValue(self) & 077])

/* {{{ */
sii_bool jsFValue__BooleanValueOf(jsFValue self);
jsFValue jsFValue__PrimitiveToNumber(jsFValue self, jsFState *in_js);
jsFValue jsFValue__PrimitiveToString(jsFValue self, jsFState *in_js);
jsFValue jsFValue__ToObject(jsFValue self, jsFState *in_js);
jsFValue jsFValueNumber__PrimitiveToNumber(jsFValue self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
SII_ROM jsFValue_vtbl *jsFValue_v(jsFValue self);
#else
#define jsFValue_v(self) jsFValue_v_(self)
#endif
/* }}} */

#define jsFValue_Type_(self) (jsFValue_v(self)->type)
#define jsFValue_BooleanValueOf_(self) (jsFValue_v(self)->booleanValueOf((self)))
#define jsFValue_PrimitiveToNumber_(self, js) (jsFValue_v((self))->primitiveToNumber((self), (js)))
#define jsFValue_PrimitiveToString_(self, in_js) (jsFValue_v((self))->primitiveToString((self), (in_js)))
#define jsFValue_ToObject_(self, in_js) (jsFValue_v((self))->toObject((self), (in_js)))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFValue_EType jsFValue_Type(jsFValue self);
sii_bool jsFValue_BooleanValueOf(jsFValue self);
jsFValue jsFValue_PrimitiveToNumber(jsFValue self, jsFState *in_js);
jsFValue jsFValue_PrimitiveToString(jsFValue self, jsFState *in_js);
jsFValue jsFValue_ToObject(jsFValue self, jsFState *in_js);
#else
#define jsFValue_Type(self) jsFValue_Type_(self)
#define jsFValue_BooleanValueOf(self) jsFValue_BooleanValueOf_(self)
#define jsFValue_PrimitiveToNumber(self, js) jsFValue_PrimitiveToNumber_(self, js)
#define jsFValue_PrimitiveToString(self, in_js) jsFValue_PrimitiveToString_(self, in_js)
#define jsFValue_ToObject(self, in_js) jsFValue_ToObject_(self, in_js)
#endif
/* }}} */

#define jsFValue_IsString_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_STRING)
#define jsFValue_IsObject_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_OBJECT)
#define jsFValue_IsLambda_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_LAMBDA)
#define jsFValue_IsNumberDouble_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_NUMBER_DOUBLE)
#define jsFValue_IsObjectPropEnum_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_OBJECTPROPENUM)
#define jsFValue_IsSubStringArray_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_SUBSTRINGARRAY)
#define jsFValue_IsJSONParser_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_JSONPARSER)
#define jsFValue_IsJSONStringifier_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_JSONSTRINGIFIER)
#define jsFValue_IsGetterSetter_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_GETTERSETTER)
#define jsFValue_IsPrimitive_(self) (!jsFValue_IsObject((self)))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_IsString(jsFValue self);
sii_bool jsFValue_IsObject(jsFValue self);
sii_bool jsFValue_IsLambda(jsFValue self);
sii_bool jsFValue_IsNumberDouble(jsFValue self);
sii_bool jsFValue_IsObjectPropEnum(jsFValue self);
sii_bool jsFValue_IsSubStringArray(jsFValue self);
sii_bool jsFValue_IsJSONParser(jsFValue self);
sii_bool jsFValue_IsJSONStringifier(jsFValue self);
sii_bool jsFValue_IsGetterSetter(jsFValue self);
sii_bool jsFValue_IsPrimitive(jsFValue self);
#else
#define jsFValue_IsString(self) jsFValue_IsString_(self)
#define jsFValue_IsObject(self) jsFValue_IsObject_(self)
#define jsFValue_IsLambda(self) jsFValue_IsLambda_(self)
#define jsFValue_IsNumberDouble(self) jsFValue_IsNumberDouble_(self)
#define jsFValue_IsObjectPropEnum(self) jsFValue_IsObjectPropEnum_(self)
#define jsFValue_IsSubStringArray(self) jsFValue_IsSubStringArray_(self)
#define jsFValue_IsJSONParser(self) jsFValue_IsJSONParser_(self)
#define jsFValue_IsJSONStringifier(self) jsFValue_IsJSONStringifier_(self)
#define jsFValue_IsGetterSetter(self) jsFValue_IsGetterSetter_(self)
#define jsFValue_IsPrimitive(self) jsFValue_IsPrimitive_(self)
#endif
/* }}} */

#define jsFValue_GetString_(self) sii_down_cast(jsFCellString *, jsFValue_RawGetCell(self))
#define jsFValue_GetCellNumberDouble_(self) sii_down_cast(jsFCellNumberDouble *, jsFValue_RawGetCell(self))
#define jsFValue_GetLambda_(self) sii_down_cast(jsFCellLambda *, jsFValue_RawGetCell(self))
#define jsFValue_GetObject_(self) sii_down_cast(jsFCellObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetFunctionLambda_(self) sii_down_cast(jsFCellFunctionLambda *, jsFValue_RawGetCell(self))
#define jsFValue_GetBooleanObject_(self) sii_down_cast(jsFCellBooleanObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetDateObject_(self) sii_down_cast(jsFCellDateObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetNumberObject_(self) sii_down_cast(jsFCellNumberObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetStringObject_(self) sii_down_cast(jsFCellStringObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetRegExpObject_(self) sii_down_cast(jsFCellRegExpObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetArrayObject_(self) sii_down_cast(jsFCellArrayObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetArgument_(self) sii_down_cast(jsFCellArgument *, jsFValue_RawGetCell(self))
#define jsFValue_GetObjectPropEnum_(self) sii_down_cast(jsFCellObjectPropEnum *, jsFValue_RawGetCell(self))
#define jsFValue_GetSubStringArray_(self) sii_down_cast(jsFCellSubStringArray *, jsFValue_RawGetCell(self))
#define jsFValue_GetJSONParser_(self) sii_down_cast(jsFCellJSONParser *, jsFValue_RawGetCell(self))
#define jsFValue_GetJSONStringifier_(self) sii_down_cast(jsFCellJSONStringifier *, jsFValue_RawGetCell(self))
#define jsFValue_GetGetterSetter_(self) sii_down_cast(jsFCellGetterSetter *, jsFValue_RawGetCell(self))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFCellString *jsFValue_GetString(jsFValue self);
jsFCellNumberDouble *jsFValue_GetCellNumberDouble(jsFValue self);
jsFCellLambda *jsFValue_GetLambda(jsFValue self);
jsFCellObject *jsFValue_GetObject(jsFValue self);
jsFCellFunctionLambda *jsFValue_GetFunctionLambda(jsFValue self);
jsFCellBooleanObject *jsFValue_GetBooleanObject(jsFValue self);
jsFCellDateObject *jsFValue_GetDateObject(jsFValue self);
jsFCellNumberObject *jsFValue_GetNumberObject(jsFValue self);
jsFCellStringObject *jsFValue_GetStringObject(jsFValue self);
jsFCellRegExpObject *jsFValue_GetRegExpObject(jsFValue self);
jsFCellArrayObject *jsFValue_GetArrayObject(jsFValue self);
jsFCellArgument *jsFValue_GetArgument(jsFValue self);
jsFCellObjectPropEnum *jsFValue_GetObjectPropEnum(jsFValue self);
jsFCellSubStringArray *jsFValue_GetSubStringArray(jsFValue self);
jsFCellJSONParser *jsFValue_GetJSONParser(jsFValue self);
jsFCellJSONStringifier *jsFValue_GetJSONStringifier(jsFValue self);
jsFCellGetterSetter *jsFValue_GetGetterSetter(jsFValue self);
#else
#define jsFValue_GetString(self) jsFValue_GetString_(self)
#define jsFValue_GetCellNumberDouble(self) jsFValue_GetCellNumberDouble_(self)
#define jsFValue_GetLambda(self) jsFValue_GetLambda_(self)
#define jsFValue_GetObject(self) jsFValue_GetObject_(self)
#define jsFValue_GetFunctionLambda(self) jsFValue_GetFunctionLambda_(self)
#define jsFValue_GetBooleanObject(self) jsFValue_GetBooleanObject_(self)
#define jsFValue_GetDateObject(self) jsFValue_GetDateObject_(self)
#define jsFValue_GetNumberObject(self) jsFValue_GetNumberObject_(self)
#define jsFValue_GetStringObject(self) jsFValue_GetStringObject_(self)
#define jsFValue_GetRegExpObject(self) jsFValue_GetRegExpObject_(self)
#define jsFValue_GetArrayObject(self) jsFValue_GetArrayObject_(self)
#define jsFValue_GetArgument(self) jsFValue_GetArgument_(self)
#define jsFValue_GetObjectPropEnum(self) jsFValue_GetObjectPropEnum_(self)
#define jsFValue_GetSubStringArray(self) jsFValue_GetSubStringArray_(self)
#define jsFValue_GetJSONParser(self) jsFValue_GetJSONParser_(self)
#define jsFValue_GetJSONStringifier(self) jsFValue_GetJSONStringifier_(self)
#define jsFValue_GetGetterSetter(self) jsFValue_GetGetterSetter_(self)
#endif
/* }}} */

#define jsFValue_IsNumberInteger_(self) jsFValue_RawIsInteger(self)
#define jsFValue_IsNumberIntegerPositive_(self) jsFValue_RawIsIntegerPositive(self)
#define jsFValue_IsNumberSpecial_(self) jsFValue_RawIsNumberSpecial(self)
#define jsFValue_IsNumberNaN_(self) jsFValue_RawIsNumberNaN(self)
#define jsFValue_IsNumberNegativeZero_(self) jsFValue_RawIsNumberNegativeZero(self)
#define jsFValue_IsNumberInfinity_(self) jsFValue_RawIsNumberInfinity(self)
#define jsFValue_IsNumberPositiveInfinity_(self) jsFValue_RawIsNumberPositiveInfinity(self)
#define jsFValue_IsNumberNegativeInfinity_(self) jsFValue_RawIsNumberNegativeInfinity(self)
#define jsFValue_GetNumberInteger_(self) jsFValue_RawGetInteger(self)
#ifdef STB_PATCHES_230
extern sii_double jsFValue_GetNumberDouble_unaligned(jsFValue self);

#define jsFValue_GetNumberDouble_(self) (jsFValue_GetNumberDouble_unaligned(self))
#else
#define jsFValue_GetNumberDouble_(self) (jsFValue_GetCellNumberDouble(self)->fDouble)
#endif

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_IsNumberInteger(jsFValue self);
sii_bool jsFValue_IsNumberIntegerPositive(jsFValue self);
sii_bool jsFValue_IsNumberSpecial(jsFValue self);
sii_bool jsFValue_IsNumberNaN(jsFValue self);
sii_bool jsFValue_IsNumberNegativeZero(jsFValue self);
sii_bool jsFValue_IsNumberInfinity(jsFValue self);
sii_bool jsFValue_IsNumberPositiveInfinity(jsFValue self);
sii_bool jsFValue_IsNumberNegativeInfinity(jsFValue self);
sii_double jsFValue_GetNumberDouble(jsFValue self);
sii_int jsFValue_GetNumberInteger(jsFValue self);
#else
#define jsFValue_IsNumberInteger(self) jsFValue_IsNumberInteger_(self)
#define jsFValue_IsNumberIntegerPositive(self) jsFValue_IsNumberIntegerPositive_(self)
#define jsFValue_IsNumberSpecial(self) jsFValue_IsNumberSpecial_(self)
#define jsFValue_IsNumberNaN(self) jsFValue_IsNumberNaN_(self)
#define jsFValue_IsNumberNegativeZero(self) jsFValue_IsNumberNegativeZero_(self)
#define jsFValue_IsNumberInfinity(self) jsFValue_IsNumberInfinity_(self)
#define jsFValue_IsNumberPositiveInfinity(self) jsFValue_IsNumberPositiveInfinity_(self)
#define jsFValue_IsNumberNegativeInfinity(self) jsFValue_IsNumberNegativeInfinity_(self)
#define jsFValue_GetNumberDouble(self) jsFValue_GetNumberDouble_(self)
#define jsFValue_GetNumberInteger(self) jsFValue_GetNumberInteger_(self)
#endif
/* }}} */

#define jsFValue_IsNumber_(self) (jsFValue_IsNumberInteger(self) || jsFValue_IsNumberDouble(self) || jsFValue_IsNumberSpecial(self))
#define jsFValue_EitherIsNumberZero_(n0, n1) (jsFValue_IsNumberZero(n0) || jsFValue_IsNumberZero(n1))
#define jsFValue_EitherIsNumberNaN_(n0, n1) (jsFValue_IsNumberNaN((n0)) || jsFValue_IsNumberNaN((n1)))
#define jsFValue_EitherIsNumberInfinity_(n0, n1) (jsFValue_IsNumberInfinity(n0) || jsFValue_IsNumberInfinity(n1))
#define jsFValue_BothIsNumberInfinity_(n0, n1) (jsFValue_IsNumberInfinity(n0) && jsFValue_IsNumberInfinity(n1))
#define jsFValue_IsNumberFinite_(self) (!jsFValue_IsNumberNaN(self) && !jsFValue_IsNumberInfinity(self))
#define jsFValue_IsNumberIdenticalSign_(left, right) (!jsFValue_IsNumberNegative((left)) == !jsFValue_IsNumberNegative((right)))
#define jsFValue_EqualNumberInteger_(left, right) jsFValue_RawEqualInteger(left, right)
#define jsFValue_LessNumberInteger_(left, right) jsFValue_RawLessInteger(left, right)
#define jsFValue_LessEqNumberInteger_(left, right) jsFValue_RawLessEqInteger(left, right)

/* {{{ */
sii_bool jsFValue_IsNumberZero(jsFValue self);
sii_bool jsFValue_IsNumberNegative(jsFValue self);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_IsNumber(jsFValue self);
sii_bool jsFValue_EitherIsNumberZero(jsFValue in_n0, jsFValue in_n1);
sii_bool jsFValue_EitherIsNumberNaN(jsFValue in_n0, jsFValue in_n1);
sii_bool jsFValue_EitherIsNumberInfinity(jsFValue in_n0, jsFValue in_n1);
sii_bool jsFValue_BothIsNumberInfinity(jsFValue in_n0, jsFValue in_n1);
sii_bool jsFValue_IsNumberFinite(jsFValue self);
sii_bool jsFValue_IsNumberIdenticalSign(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_EqualNumberInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_LessNumberInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_LessEqNumberInteger(jsFValue in_left, jsFValue in_right);
#else
#define jsFValue_IsNumber(self) jsFValue_IsNumber_(self)
#define jsFValue_EitherIsNumberZero(n0, n1) jsFValue_EitherIsNumberZero_(n0, n1)
#define jsFValue_EitherIsNumberNaN(n0, n1) jsFValue_EitherIsNumberNaN_(n0, n1)
#define jsFValue_EitherIsNumberInfinity(n0, n1) jsFValue_EitherIsNumberInfinity_(n0, n1)
#define jsFValue_BothIsNumberInfinity(n0, n1) jsFValue_BothIsNumberInfinity_(n0, n1)
#define jsFValue_IsNumberFinite(self) jsFValue_IsNumberFinite_(self)
#define jsFValue_IsNumberIdenticalSign(left, right) jsFValue_IsNumberIdenticalSign_(left, right)
#define jsFValue_EqualNumberInteger(left, right) jsFValue_EqualNumberInteger_(left, right)
#define jsFValue_LessNumberInteger(left, right) jsFValue_LessNumberInteger_(left, right)
#define jsFValue_LessEqNumberInteger(left, right) jsFValue_LessEqNumberInteger_(left, right)
#endif
/* }}} */

#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_ValueOf(sii_addr_int in_raw_value);
#else
#define jsFValue_ValueOf(raw_value) ((jsFValue)(raw_value))
#endif

#define jsFValue_ValueOfNumberInteger_(n) jsFValue_ValueOf(jsFValue_RawConstructInteger(n))
#define jsFValue_ValueOfCell_(cell) jsFValue_ValueOf(jsFValue_RawConstructCell(cell))
#define jsFValue_ValueOfVarRef_(n) jsFValue_ValueOf(jsFValue_RawConstructVarRef(n))
#define jsFValue_ValueOfBooleanFalse_() jsFValue_ValueOf(jsFValue_RawConstructBooleanFalse())
#define jsFValue_ValueOfBooleanTrue_() jsFValue_ValueOf(jsFValue_RawConstructBooleanTrue())
#define jsFValue_ValueOfBoolean_(b) jsFValue_ValueOf((b) ? jsFValue_RawConstructBooleanTrue() : jsFValue_RawConstructBooleanFalse())
#define jsFValue_ValueOfNumberNaN_() jsFValue_ValueOf(jsFValue_RawConstructNumberNaN())
#define jsFValue_ValueOfNumberNegativeZero_() jsFValue_ValueOf(jsFValue_RawConstructNumberNegativeZero())
#define jsFValue_ValueOfNumberPositiveInfinity_() jsFValue_ValueOf(jsFValue_RawConstructNumberPositiveInfinity())
#define jsFValue_ValueOfNumberNegativeInfinity_() jsFValue_ValueOf(jsFValue_RawConstructNumberNegativeInfinity())
#define jsFValue_ValueOfVoid_() jsFValue_ValueOf(jsFValue_RawConstructVoid())
#define jsFValue_ValueOfError_() jsFValue_ValueOf(jsFValue_RawConstructError())
#define jsFValue_ValueOfUndefined_() jsFValue_ValueOf(jsFValue_RawConstructUndefined())
#define jsFValue_ValueOfNull_() jsFValue_ValueOf(jsFValue_RawConstructNull())
#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_ValueOfOpaque_(sii_opaque in_raw_value);
#else
#define jsFValue_ValueOfOpaque_(v) jsFValue_ValueOf(sii_reint_cast(sii_addr_int, v))
#endif

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_ValueOfNumberInteger(sii_int in_n);
jsFValue jsFValue_ValueOfCell(void *in_cell);
jsFValue jsFValue_ValueOfVarRef(sii_int in_n);
jsFValue jsFValue_ValueOfBooleanFalse(void);
jsFValue jsFValue_ValueOfBooleanTrue(void);
jsFValue jsFValue_ValueOfBoolean(sii_bool in_b);
jsFValue jsFValue_ValueOfNumberNaN(void);
jsFValue jsFValue_ValueOfNumberNegativeZero(void);
jsFValue jsFValue_ValueOfNumberPositiveInfinity(void);
jsFValue jsFValue_ValueOfNumberNegativeInfinity(void);
jsFValue jsFValue_ValueOfVoid(void);
jsFValue jsFValue_ValueOfError(void);
jsFValue jsFValue_ValueOfUndefined(void);
jsFValue jsFValue_ValueOfNull(void);
jsFValue jsFValue_ValueOfOpaque(sii_opaque in_v);
#else
#define jsFValue_ValueOfNumberInteger(n) jsFValue_ValueOfNumberInteger_(n)
#define jsFValue_ValueOfCell(cell) jsFValue_ValueOfCell_(cell)
#define jsFValue_ValueOfVarRef(n) jsFValue_ValueOfVarRef_(n)
#define jsFValue_ValueOfBooleanFalse() jsFValue_ValueOfBooleanFalse_()
#define jsFValue_ValueOfBooleanTrue() jsFValue_ValueOfBooleanTrue_()
#define jsFValue_ValueOfBoolean(b) jsFValue_ValueOfBoolean_(b)
#define jsFValue_ValueOfNumberNaN() jsFValue_ValueOfNumberNaN_()
#define jsFValue_ValueOfNumberNegativeZero() jsFValue_ValueOfNumberNegativeZero_()
#define jsFValue_ValueOfNumberPositiveInfinity() jsFValue_ValueOfNumberPositiveInfinity_()
#define jsFValue_ValueOfNumberNegativeInfinity() jsFValue_ValueOfNumberNegativeInfinity_()
#define jsFValue_ValueOfVoid() jsFValue_ValueOfVoid_()
#define jsFValue_ValueOfError() jsFValue_ValueOfError_()
#define jsFValue_ValueOfUndefined() jsFValue_ValueOfUndefined_()
#define jsFValue_ValueOfNull() jsFValue_ValueOfNull_()
#define jsFValue_ValueOfOpaque(v) jsFValue_ValueOfOpaque_(v)
#endif
/* }}} */

#define jsFValue_ValueOfString_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfCellNumberDouble_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfLambda_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfObject_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfObjectPropEnum_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfSubStringArray_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfJSONParser_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfJSONStringifier_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfGetterSetter_(cell) jsFValue_ValueOfCell(cell)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_ValueOfString(jsFCellString *in_cell);
jsFValue jsFValue_ValueOfCellNumberDouble(jsFCellNumberDouble *in_cell);
jsFValue jsFValue_ValueOfLambda(jsFCellLambda *in_cell);
jsFValue jsFValue_ValueOfObject(jsFCellObject *in_cell);
jsFValue jsFValue_ValueOfObjectPropEnum(jsFCellObjectPropEnum *in_cell);
jsFValue jsFValue_ValueOfSubStringArray(jsFCellSubStringArray *in_cell);
jsFValue jsFValue_ValueOfJSONParser(jsFCellJSONParser *in_cell);
jsFValue jsFValue_ValueOfJSONStringifier(jsFCellJSONStringifier *in_cell);
jsFValue jsFValue_ValueOfGetterSetter(jsFCellGetterSetter *in_cell);
#else
#define jsFValue_ValueOfString(cell) jsFValue_ValueOfString_(cell)
#define jsFValue_ValueOfCellNumberDouble(cell) jsFValue_ValueOfCellNumberDouble_(cell)
#define jsFValue_ValueOfLambda(cell) jsFValue_ValueOfLambda_(cell)
#define jsFValue_ValueOfObject(cell) jsFValue_ValueOfObject_(cell)
#define jsFValue_ValueOfObjectPropEnum(cell) jsFValue_ValueOfObjectPropEnum_(cell)
#define jsFValue_ValueOfSubStringArray(cell) jsFValue_ValueOfSubStringArray_(cell)
#define jsFValue_ValueOfJSONParser(cell) jsFValue_ValueOfJSONParser_(cell)
#define jsFValue_ValueOfJSONStringifier(cell) jsFValue_ValueOfJSONStringifier_(cell)
#define jsFValue_ValueOfGetterSetter(cell) jsFValue_ValueOfGetterSetter_(cell)
#endif
/* }}} */

#define jsFValue_PropRefErrorToValue_(error) jsFValue_ValueOf(jsFValue_gPropRefErrorToValueTable[(error)])

/* {{{ */
extern SII_ROM sii_addr_int jsFValue_gPropRefErrorToValueTable[3];
#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_PropRefErrorToValue(jsFPropertyRef_EError in_error);
#else
#define jsFValue_PropRefErrorToValue(error) jsFValue_PropRefErrorToValue_(error)
#endif
/* }}} */

#define jsFValue_NumberToInt32_(self) (jsFValue_IsNumberInteger(self) ? jsFValue_GetNumberInteger(self) : jsFValue_NumberDoubleToInt32(self))
#define jsFValue_NumberToUInt32_(self) (jsFValue_IsNumberInteger(self) ? sii_numeric_cast(sii_word, jsFValue_GetNumberInteger(self)) : jsFValue_NumberDoubleToUInt32(self))
#define jsFValue_NumberToUInt16_(self) (jsFValue_IsNumberInteger(self) ? sii_numeric_cast(sii_half, jsFValue_GetNumberInteger(self)) : jsFValue_NumberDoubleToUInt16(self))
#define jsFValue_NumberLongIntToValue_(n, js) jsFValue_NumberFiniteDoubleToValue(sii_numeric_cast(sii_double, n), js)
#define jsFValue_NumberIntegerToValue_(n, js) (SII_JS_INT_MIN <= (n) && (n) <= SII_JS_INT_MAX ? jsFValue_ValueOfNumberInteger(n) : jsFValue_NumberLongIntToValue(n, js))
#define jsFValue_NumberLongUInt32ToValue_(un, js) jsFValue_NumberFiniteDoubleToValue(sii_numeric_cast(sii_double, un), js)
#define jsFValue_NumberUInt32ToValue_(un, js) ((un) <= SII_JS_INT_MAX ? jsFValue_ValueOfNumberInteger(un) : jsFValue_NumberLongUInt32ToValue(un, js))
#define jsFValue_NegNumberInteger_(self) jsFValue_ValueOf(jsFValue_RawNegInteger(self))
#define jsFValue_IncNumberInteger_(self) jsFValue_ValueOf(jsFValue_RawIncInteger(self))
#define jsFValue_DecNumberInteger_(self) jsFValue_ValueOf(jsFValue_RawDecInteger(self))
#define jsFValue_RShiftNumberInteger_(self, un) jsFValue_ValueOf(jsFValue_RawRShiftInteger(self, un))
#define jsFValue_BitNotNumberInteger_(self) jsFValue_ValueOf(jsFValue_RawBitNotInteger(self))
#define jsFValue_BitAndNumberInteger_(left, right) jsFValue_ValueOf(jsFValue_RawBitAndInteger(left, right))
#define jsFValue_BitOrNumberInteger_(left, right) jsFValue_ValueOf(jsFValue_RawBitOrInteger(left, right))
#define jsFValue_BitXorNumberInteger_(left, right) jsFValue_ValueOf(jsFValue_RawBitXorInteger(left, right))
#ifdef SII_CONFIG_JS_USE_CONTEXTGC
#define jsFValue_ContextGCMark_(self) { if (jsFValue_IsCell(self)) jsFCell_ContextGCMark(jsFValue_GetCell(self)); }
#else
#define jsFValue_ContextGCMark_(self) {}
#endif
#define jsFValue_PGetCellField_(self) (jsFValue_IsCell(*self) ? sii_reint_cast(jsFCell **, self) : sii_nil)

/* {{{ */
void jsFValue_Mark(jsFValue self, sii_int in_generation);
jsFValue jsFValue_NumberFiniteDoubleToValue(sii_double in_n, jsFState *in_js);
jsFValue jsFValue_NumberDoubleToValue(sii_double in_n, jsFState *in_js);
sii_bool jsFValue_PrimitiveToInteger(jsFValue self, jsFState *in_js, sii_int *out_n);
sii_int jsFValue_NumberDoubleToInt32(jsFValue self);
sii_word jsFValue_NumberDoubleToUInt32(jsFValue self);
sii_half jsFValue_NumberDoubleToUInt16(jsFValue self);
sii_bool jsFValue_EqualNumber(jsFValue left, jsFValue right);
jsFValue jsFValue_ComparePrimitiveLess(jsFValue in_left, jsFState *in_js, jsFValue in_right);
jsFValue jsFValue_ComparePrimitiveLessEq(jsFValue in_left, jsFState *in_js, jsFValue in_right);
#ifdef SII_CONFIG_DEBUG
sii_int jsFValue_NumberToInt32(jsFValue self);
sii_word jsFValue_NumberToUInt32(jsFValue self);
sii_half jsFValue_NumberToUInt16(jsFValue self);
jsFValue jsFValue_NumberLongIntToValue(sii_int in_n, jsFState *in_js);
jsFValue jsFValue_NumberIntegerToValue(sii_int in_n, jsFState *in_js);
jsFValue jsFValue_NumberLongUInt32ToValue(sii_word in_un, jsFState *in_js);
jsFValue jsFValue_NumberUInt32ToValue(sii_word in_un, jsFState *in_js);
jsFValue jsFValue_NegNumberInteger(jsFValue self);
jsFValue jsFValue_IncNumberInteger(jsFValue self);
jsFValue jsFValue_DecNumberInteger(jsFValue self);
jsFValue jsFValue_RShiftNumberInteger(jsFValue self, sii_word in_un);
jsFValue jsFValue_BitNotNumberInteger(jsFValue self);
jsFValue jsFValue_BitAndNumberInteger(jsFValue in_left, jsFValue in_right);
jsFValue jsFValue_BitOrNumberInteger(jsFValue in_left, jsFValue in_right);
jsFValue jsFValue_BitXorNumberInteger(jsFValue in_left, jsFValue in_right);
void jsFValue_ContextGCMark(jsFValue self);
jsFCell **jsFValue_PGetCellField(jsFValue *self);
#else
#define jsFValue_NumberToInt32(self) jsFValue_NumberToInt32_(self)
#define jsFValue_NumberToUInt32(self) jsFValue_NumberToUInt32_(self)
#define jsFValue_NumberToUInt16(self) jsFValue_NumberToUInt16_(self)
#define jsFValue_NumberLongIntToValue(n, js) jsFValue_NumberLongIntToValue_(n, js)
#define jsFValue_NumberIntegerToValue(n, js) jsFValue_NumberIntegerToValue_(n, js)
#define jsFValue_NumberLongUInt32ToValue(un, js) jsFValue_NumberLongUInt32ToValue_(un, js)
#define jsFValue_NumberUInt32ToValue(un, js) jsFValue_NumberUInt32ToValue_(un, js)
#define jsFValue_NegNumberInteger(self) jsFValue_NegNumberInteger_(self)
#define jsFValue_IncNumberInteger(self) jsFValue_IncNumberInteger_(self)
#define jsFValue_DecNumberInteger(self) jsFValue_DecNumberInteger_(self)
#define jsFValue_RShiftNumberInteger(self, un) jsFValue_RShiftNumberInteger_(self, un)
#define jsFValue_BitNotNumberInteger(self) jsFValue_BitNotNumberInteger_(self)
#define jsFValue_BitAndNumberInteger(left, right) jsFValue_BitAndNumberInteger_(left, right)
#define jsFValue_BitOrNumberInteger(left, right) jsFValue_BitOrNumberInteger_(left, right)
#define jsFValue_BitXorNumberInteger(left, right) jsFValue_BitXorNumberInteger_(left, right)
#define jsFValue_ContextGCMark(self) jsFValue_ContextGCMark_(self)
#define jsFValue_PGetCellField(self) jsFValue_PGetCellField_(self)
#endif
#ifdef SII_CONFIG_DEBUG
void jsFValue_DebugDump(jsFValue self);
sii_bool jsFValue_IsValidInternalValue(jsFValue self);
sii_bool jsFValue_IsValidJSValue(jsFValue self);
#endif
/* }}} */

/* table
 *   The word worm stands for 'write once read many' */

struct jsFWormTable_ {
    jsFValue *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFWormTable_ jsFWormTable;

struct jsFWormTableIter_ {
    sii_int fIndex;
};
typedef struct jsFWormTableIter_ jsFWormTableIter;

/* code buffer */

#include <sii/jsopcode.h>

#ifdef SII_CONFIG_JS_DEBUG
struct dbgstruct_
{
	sii_int occupied;
	sii_int line;
	sii_int pos;
	sii_pix scriptpix;
};
typedef struct dbgstruct_ dbgstruct;
#endif
struct jsFCodeWord_ {
    union {
        jsFInstruction_EOpCode OpCode;
        sii_opaque Opaque;
        sii_int VarSlot;
        sii_int Constant;
        sii_int Integer;
        sii_bool Boolean;
        sii_int GlobalVar;
        sii_word ArrayIndex;
        sii_int SP;
        sii_int PC;
#ifdef SII_CONFIG_JS_DEBUG
		dbgstruct DBG;
#endif
    } u;
};
typedef struct jsFCodeWord_ jsFCodeWord;

struct jsFGlobalVarRefCode_ {
    sii_int fOpCodeOffset;
    sii_int fOperandOffset;
};
typedef struct jsFGlobalVarRefCode_ jsFGlobalVarRefCode;

/* {{{ */
#ifdef SII_CONFIG_DEBUG
#define SII_JS_OPERAND_OFFSET(i) ((i) + 2)
#else
#define SII_JS_OPERAND_OFFSET(i) ((i))
#endif

struct jsFCodeBuffer_ {
    jsFCodeWord *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
    void **fVMLabelAddressTable;
#endif
    sii_int fLastPCBuffer[jsFCodeBuffer_LAST_PC_BUFFER_SIZE];
    sii_int fLastPCBufferIndex;
    /* global variable references for code patch */
    jsFGlobalVarRefCode *fGlobalRefBuffer;
    sii_int fGlobalRefBufferSize;
    sii_int fGlobalRefCurrentLength;
};

/* string set */

struct jsFStringSet_ {
    /* Note that fBufferSize is in FBag's fUserData. */
    jsFCellString **fStringBuffer;
    sii_bool *fCheckBuffer;
    sii_int fCurrentLength;
    sii_bool fCheckRepetition;
};
typedef struct jsFStringSet_ jsFStringSet;

struct jsFStringSetIter_ {
    sii_int fIndex;
};
typedef struct jsFStringSetIter_ jsFStringSetIter;

#define jsFStringSet_Append(self, js, s) jsFStringSet_AppendX((self), (js), (s), sii_true)
#define jsFStringSet_AppendWithCheck(self, js, s, check) jsFStringSet_AppendX((self), (js), (s), (check))
#define jsFStringSet_AppendIndex(self, js, n) jsFStringSet_AppendIndexX((self), (js), (n), sii_true)
#define jsFStringSet_AppendIndexWithCheck(self, js, n, check) jsFStringSet_AppendIndexX((self), (js), (n), (check))

sii_bool jsFStringSet_AppendX(jsFStringSet *self, jsFState *in_js, jsFCellString *in_s, sii_bool in_check);
sii_bool jsFStringSet_AppendIndexX(jsFStringSet *self, jsFState *in_js, sii_word in_n, sii_bool in_check);

#define jsFStringSet_IterHead_(self, iter) ((void)((iter)->fIndex = 0))
#define jsFStringSet_IterValid_(self, iter) ((iter)->fIndex < (self)->fCurrentLength)
#define jsFStringSet_IterNext_(self, iter) ((void)(++(iter)->fIndex))
#define jsFStringSet_IterPeek_(self, iter) ((self)->fStringBuffer[(iter)->fIndex])
#define jsFStringSet_IterPeekCheck_(self, iter) ((self)->fCheckBuffer[(iter)->fIndex])
#define jsFStringSet_IsEmpty_(self) ((self)->fCurrentLength == 0)
#define jsFStringSet_SetCheckRepetition_(self, b) ((void)((self)->fCheckRepetition = (b)))

#ifdef SII_CONFIG_DEBUG
void jsFStringSet_IterHead(jsFStringSet *self, jsFStringSetIter *out_iter);
sii_bool jsFStringSet_IterValid(jsFStringSet *self, jsFStringSetIter *in_iter);
void jsFStringSet_IterNext(jsFStringSet *self, jsFStringSetIter *inout_iter);
jsFCellString *jsFStringSet_IterPeek(jsFStringSet *self, jsFStringSetIter *in_iter);
sii_bool jsFStringSet_IterPeekCheck(jsFStringSet *self, jsFStringSetIter *in_iter);
sii_bool jsFStringSet_IsEmpty(jsFStringSet *self);
void jsFStringSet_SetCheckRepetition(jsFStringSet *self, sii_bool in_check_repetition);
#else
#define jsFStringSet_IterHead(self, iter) jsFStringSet_IterHead_(self, iter)
#define jsFStringSet_IterValid(self, iter) jsFStringSet_IterValid_(self, iter)
#define jsFStringSet_IterNext(self, iter) jsFStringSet_IterNext_(self, iter)
#define jsFStringSet_IterPeek(self, iter) jsFStringSet_IterPeek_(self, iter)
#define jsFStringSet_IterPeekCheck(self, iter) jsFStringSet_IterPeekCheck_(self, iter)
#define jsFStringSet_IsEmpty(self) jsFStringSet_IsEmpty_(self)
#define jsFStringSet_SetCheckRepetition(self, b) jsFStringSet_SetCheckRepetition_(self, b)
#endif

/* substring array */

struct jsFSubStringItem_ {
    jsFCellString *fString;
    sii_int fHead;
    sii_int fTail;
};
typedef struct jsFSubStringItem_ jsFSubStringItem;

struct jsFSubStringSet_ {
    /* Note that fBufferSize is in FBag's fUserData. */
    jsFSubStringItem *fBuffer;
    sii_int fCurrentLength;
    sii_int fTotalChars;
};
typedef struct jsFSubStringSet_ jsFSubStringSet;

/* exception handler */

struct jsFExceptionHandler_ {
    sii_int fTryFromPC;    /* inclusive */
    sii_int fTryToPC;      /* exclusive */
    sii_int fHandlerPC;
    sii_int fExceptionVarSlot;
};
typedef struct jsFExceptionHandler_ jsFExceptionHandler;

struct jsFExceptionHandlerTable_ {
    jsFExceptionHandler *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFExceptionHandlerTable_ jsFExceptionHandlerTable;

#ifdef SII_CONFIG_JS_USE_JIT

/* jit related */

/* jsFNativeFunction */

struct jsFNativeFunction_ {
    sii_int fFlag;
    void *fCodeBuffer;
    jasmFFunction *fCode;
};
typedef struct jsFNativeFunction_ jsFNativeFunction;

#endif

/* gc cell */

#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY

struct jsFCellTraceInfo_ {
    sii_int fBacktraceLength;
    void *fBacktrace[8];
};
typedef struct jsFCellTraceInfo_ jsFCellTraceInfo;

#endif

struct jsFCell_vtbl_ {
    jsFValue_vtbl b;
    void (*tidy)(jsFCell *self, jsFGlobalState *in_gs);
    sii_int (*count_child_cells)(jsFCell *self);
    jsFCell **(*get_nth_field)(jsFCell *self, sii_int in_n);
    void (*context_gc_tidy)(jsFCell *self, jsFGlobalState *in_gs);
};
typedef struct jsFCell_vtbl_ jsFCell_vtbl;

struct jsFCell_ {
    SII_ROM jsFCell_vtbl *v;
    SII_DR(jsFValue_EType, sii_tiny) fValueType; /* just to access jsFCell_vtbl::jsFValue_vtbl::type quickly */
    sii_tiny fGeneration;
    sii_tiny fContextGCMark;
    sii_tiny fGCMark;
    sii_int fGCCookie;
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
    jsFCellTraceInfo fCellTraceInfo;
#endif
};

#define jsFCell_GCMark_DelRefOnTrial    0x80    /* jsFCell::fGCMark, for jsbinding */

#define jsFCell_GetMarkFlag_(self) ((self)->fGCMark & 1)
#define jsFCell_SetMarkFlag_(self) ((self)->fGCMark |= 1)
#define jsFCell_ClearMarkFlag_(self) ((self)->fGCMark &= ~1)
#define jsFCell_SetVTable_(self, vtbl) ((void)((self)->v = (vtbl), (self)->fValueType = sii_reint_cast(SII_DR(jsFValue_EType, sii_tiny), (vtbl)->b.type)))

#ifdef SII_CONFIG_JS_USE_CONTEXTGC
#define jsFCell_ContextGCMark_(self) ((void)((self)->fContextGCMark = 1))
#else
#define jsFCell_ContextGCMark_(self) ((void)0)
#endif

#ifdef SII_CONFIG_DEBUG
sii_int jsFCell_GetMarkFlag(jsFCell *self);
void jsFCell_SetMarkFlag(jsFCell *self);
void jsFCell_ClearMarkFlag(jsFCell *self);
void jsFCell_SetVTable(jsFCell *self, SII_ROM jsFCell_vtbl *in_vtbl);
void jsFCell_ContextGCMark(jsFCell *self);
#else
#define jsFCell_GetMarkFlag(self) jsFCell_GetMarkFlag_(self)
#define jsFCell_SetMarkFlag(self) jsFCell_SetMarkFlag_(self)
#define jsFCell_ClearMarkFlag(self) jsFCell_ClearMarkFlag_(self)
#define jsFCell_SetVTable(self, vtbl) jsFCell_SetVTable_(self, vtbl)
#define jsFCell_ContextGCMark(self) jsFCell_ContextGCMark_(self)
#endif

/* gc cell (string) */

struct jsFCellString_vtbl_ {
    SII_ROM jsFCell_vtbl b;
    sii_wchar *(*get_buffer)(jsFCellString *self);
};

struct jsFStringBuffer_ {
    /* Note that fBufferSize is in FBag's fUserData. */
    sii_wchar fBuffer[1]; /* It's variable length. */
};
typedef struct jsFStringBuffer_ jsFStringBuffer;

struct jsFSharedStringBuffer_ {
    /* Note that fLength is in FBag's fUserData. */
    jsFStringBuffer *fBuffer;
    sii_int fRefCount;
};
typedef struct jsFSharedStringBuffer_ jsFSharedStringBuffer;

typedef struct jsFCellFixedString_ jsFCellFixedString;
struct jsFCellFixedString_ {
    jsFCell b;      /* Must be a position same as jsFCellString. */
    sii_int fLength; /* ditto */
    jsFCellFixedString *fParent, *fLeft, *fRight;
    sii_int fFullHash;
    sii_wchar fBuffer[1]; /* It's varible length. */
};

struct jsFNormalString_ {
    jsFStringBuffer *fBuffer;
};
typedef struct jsFNormalString_ jsFNormalString;

struct jsFSharedString_ {
    jsFSharedStringBuffer *fBuffer;
    sii_int fOffset;
};
typedef struct jsFSharedString_ jsFSharedString;

struct jsFSmallStringDummyBufferToComputeSize_ {
    union {
        jsFNormalString NormalString;
        jsFSharedString SharedString;
    } u;
};
typedef struct jsFSmallStringDummyBufferToComputeSize_ jsFSmallStringDummyBufferToComputeSize;
#define jsFSmallString_BUFFER_SIZE (sii_sizeof(jsFSmallStringDummyBufferToComputeSize) / sii_sizeof(sii_wchar))

struct jsFSmallString_ {
    sii_wchar fBuffer[jsFSmallString_BUFFER_SIZE];
};
typedef struct jsFSmallString_ jsFSmallString;

struct jsFCellString_ {
    jsFCell b;
    sii_int fLength;
    union {
        jsFNormalString NormalString;
        jsFSmallString SmallString;
        jsFSharedString SharedString;
    } u;
};

extern SII_ROM jsFCellString_vtbl jsFCellFixedString_gVTable;
extern SII_ROM jsFCellString_vtbl jsFCellNormalString_gVTable;
extern SII_ROM jsFCellString_vtbl jsFCellSmallString_gVTable;
extern SII_ROM jsFCellString_vtbl jsFCellSharedString_gVTable;
#define jsFCellString_IsFixedString_(self)  ((self)->b.v == &jsFCellFixedString_gVTable.b)
#define jsFCellString_IsNormalString_(self) ((self)->b.v == &jsFCellNormalString_gVTable.b)
#define jsFCellString_IsSmallString_(self) ((self)->b.v == &jsFCellSmallString_gVTable.b)
#define jsFCellString_IsSharedString_(self) ((self)->b.v == &jsFCellSharedString_gVTable.b)
#define jsFCellString_Length_(self) ((self)->fLength)
#define jsFCellString_GetBuffer_(self) ((*sii_down_cast(jsFCellString_vtbl *, (self)->b.v)->get_buffer)(self))
#define jsFCellString_FixedStringHash_(self) (sii_reint_cast(jsFCellFixedString *, (self))->fFullHash)

#define jsFCellString_AppendCS_(self, state, s) jsFCellString_AppendSS((self), (state), (s), sii_uc_strlen(s))
#define jsFCellString_AppendCSA_(self, state, s) jsFCellString_AppendSSA((self), (state), (s), sii_ac_strlen(s))
#define jsFCellString_AppendFCS_(self, state, s) jsFCellString_AppendSS((self), (state), jsFCellString_GetBuffer(s), jsFCellString_Length(s))
#define jsFCellString_MakeLowerCase_(self, state) jsFCellString_MakeXXXCase((self), (state), sii_uc_tolower_simple)
#define jsFCellString_MakeUpperCase_(self, state) jsFCellString_MakeXXXCase((self), (state), sii_uc_toupper_simple)
#define jsFCellString_MakeTrimmed_(self, state) jsFCellString_MakeTrimmedXXX((self), (state), jsutil_trim_StrWhiteSpaceChar)
#define jsFCellString_MakeTrimmedLeft_(self, state) jsFCellString_MakeTrimmedXXX((self), (state), jsutil_trim_left_StrWhiteSpaceChar)
#define jsFCellString_MakeTrimmedRight_(self, state) jsFCellString_MakeTrimmedXXX((self), (state), jsutil_trim_right_StrWhiteSpaceChar)
#define jsFCellString_EqualSS_(self, s, len) sii_uc_ss_streq_ss(jsFCellString_GetBuffer(self), jsFCellString_Length(self), (s), (len))
#define jsFCellString_EqualCS_(self, s) jsFCellString_EqualSS(self, s, sii_uc_strlen(s))
#define jsFState_NewCellFixedStringCS_(self, s) jsFState_NewCellFixedStringSS(self, s, sii_uc_strlen(s))
#define jsFState_NewCellFixedStringCSA_(self, s) jsFState_NewCellFixedStringSSA(self, s, sii_ac_strlen(s))
#define jsFState_NewCellFixedStringFS_(self, s) jsFState_NewCellFixedStringSS(self, FString_GetBuffer(s), FString_Length(s))
#define jsFState_NewCellFixedStringFCS_(self, s) jsFState_NewCellFixedStringSS(self, jsFCellString_GetBuffer(s), jsFCellString_Length(s))
#define jsFState_NewCellStringCS_(self, s) jsFState_NewCellStringSS(self, s, sii_uc_strlen(s))
#define jsFState_NewCellStringCSA_(self, s) jsFState_NewCellStringSSA(self, s, sii_ac_strlen(s))

/* {{{ */
jsFCellString *jsFState_NewCellString(jsFState *self, sii_int in_capacity);
void jsFCellString_TrimToLength(jsFCellString *self, jsFState *in_js);
sii_bool jsFCellString_AppendChar(jsFCellString *self, jsFState *in_js, sii_int in_c);
sii_bool jsFCellString_AppendSS(jsFCellString *self, jsFState *in_js, sii_wchar *in_s, sii_int in_len);
sii_bool jsFCellString_AppendSSA(jsFCellString *self, jsFState *in_js, sii_char *in_s, sii_int in_len);
sii_bool jsFCellString_AppendN(jsFCellString *self, jsFState *in_js, sii_int in_n);
sii_bool jsFCellString_AppendUN(jsFCellString *self, jsFState *in_js, sii_word in_un);
jsFCellString *jsFCellString_MakeSubstring(jsFCellString *self, jsFState *in_js, sii_int in_head, sii_int in_tail);
jsFCellString *jsFCellString_MakeConcatFCS(jsFCellString *self, jsFState *in_js, jsFCellString *in_right);
jsFCellString *jsFCellString_MakeXXXCase(jsFCellString *self, jsFState *in_js, sii_uc_toxxx_simple_proc in_proc);
jsFCellString *jsFCellString_MakeTrimmedXXX(jsFCellString *self, jsFState *in_js, jsutil_trim_xxx_proc in_proc);
typedef jsFCellString *(*jsFCellString_MakeURIProc)(jsFCellString *self, jsFState *in_js, sii_int in_set, sii_int *out_err);
jsFCellString *jsFCellString_MakeDecodeURI(jsFCellString *self, jsFState *in_js, sii_int in_set, sii_int *out_err);
jsFCellString *jsFCellString_MakeEncodeURI(jsFCellString *self, jsFState *in_js, sii_int in_set, sii_int *out_err);
typedef jsFCellString *(*jsFCellString_MakeEscapeProc)(jsFCellString *in_s, jsFState *in_js);
jsFCellString *jsFCellString_MakeEscape(jsFCellString *in_s, jsFState *in_js);
jsFCellString *jsFCellString_MakeUnescape(jsFCellString *in_s, jsFState *in_js);
sii_int jsFCellString_LocaleCompare(jsFCellString *self, jsFCellString *in_s);
sii_bool jsFCellString_EqualFCS(jsFCellString *self, jsFCellString *in_s);
jsFCellString *jsFState_NewCellFixedStringChar(jsFState *self, sii_int in_c);
jsFCellString *jsFState_NewCellFixedStringSS(jsFState *self, sii_wchar *in_s, sii_int in_len);
jsFCellString *jsFState_NewCellFixedStringSSA(jsFState *self, sii_char *in_s, sii_int in_len);
jsFCellString *jsFState_NewCellFixedStringN(jsFState *self, sii_int in_n);
jsFCellString *jsFState_NewCellFixedStringUN(jsFState *self, sii_word in_n);
jsFCellString *jsFState_NewCellStringChar(jsFState *self, sii_int in_c);
jsFCellString *jsFState_NewCellStringSS(jsFState *self, sii_wchar *in_s, sii_int in_len);
jsFCellString *jsFState_NewCellStringSSA(jsFState *self, sii_char *in_s, sii_int in_len);
jsFCellString *jsFState_NewCellStringN(jsFState *self, sii_int in_n);
jsFCellString *jsFState_NewCellStringUN(jsFState *self, sii_word in_n);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellString_IsFixedString(jsFCellString *self);
sii_bool jsFCellString_IsNormalString(jsFCellString *self);
sii_bool jsFCellString_IsSmallString(jsFCellString *self);
sii_bool jsFCellString_IsSharedString(jsFCellString *self);
sii_int jsFCellString_Length(jsFCellString *self);
sii_wchar *jsFCellString_GetBuffer(jsFCellString *self);
sii_int jsFCellString_FixedStringHash(jsFCellString *self);
sii_bool jsFCellString_AppendCS(jsFCellString *self, jsFState *in_js, sii_wchar *in_s);
sii_bool jsFCellString_AppendCSA(jsFCellString *self, jsFState *in_js, sii_char *in_s);
sii_bool jsFCellString_AppendFCS(jsFCellString *self, jsFState *in_js, jsFCellString *in_s);
jsFCellString *jsFCellString_MakeLowerCase(jsFCellString *self, jsFState *in_js);
jsFCellString *jsFCellString_MakeUpperCase(jsFCellString *self, jsFState *in_js);
jsFCellString *jsFCellString_MakeTrimmed(jsFCellString *self, jsFState *in_js);
jsFCellString *jsFCellString_MakeTrimmedLeft(jsFCellString *self, jsFState *in_js);
jsFCellString *jsFCellString_MakeTrimmedRight(jsFCellString *self, jsFState *in_js);
sii_bool jsFCellString_EqualSS(jsFCellString *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsFCellString_EqualCS(jsFCellString *self, sii_wchar *in_s);
jsFCellString *jsFState_NewCellFixedStringCS(jsFState *self, sii_wchar *in_s);
jsFCellString *jsFState_NewCellFixedStringCSA(jsFState *self, sii_char *in_s);
jsFCellString *jsFState_NewCellFixedStringFS(jsFState *self, FString *in_s);
jsFCellString *jsFState_NewCellFixedStringFCS(jsFState *self, jsFCellString *in_s);
jsFCellString *jsFState_NewCellStringCS(jsFState *self, sii_wchar *in_s);
jsFCellString *jsFState_NewCellStringCSA(jsFState *self, sii_char *in_s);
#else
#define jsFCellString_IsFixedString(self) jsFCellString_IsFixedString_(self)
#define jsFCellString_IsNormalString(self) jsFCellString_IsNormalString_(self)
#define jsFCellString_IsSmallString(self) jsFCellString_IsSmallString_(self)
#define jsFCellString_IsSharedString(self) jsFCellString_IsSharedString_(self)
#define jsFCellString_Length(self) jsFCellString_Length_(self)
#define jsFCellString_GetBuffer(self) jsFCellString_GetBuffer_(self)
#define jsFCellString_FixedStringHash(self)  jsFCellString_FixedStringHash_(self)
#define jsFCellString_AppendCS(self, state, s) jsFCellString_AppendCS_(self, state, s)
#define jsFCellString_AppendCSA(self, state, s) jsFCellString_AppendCSA_(self, state, s)
#define jsFCellString_AppendFCS(self, state, s) jsFCellString_AppendFCS_(self, state, s)
#define jsFCellString_MakeLowerCase(self, state) jsFCellString_MakeLowerCase_(self, state)
#define jsFCellString_MakeUpperCase(self, state) jsFCellString_MakeUpperCase_(self, state)
#define jsFCellString_MakeTrimmed(self, state) jsFCellString_MakeTrimmed_(self, state)
#define jsFCellString_MakeTrimmedLeft(self, state) jsFCellString_MakeTrimmedLeft_(self, state)
#define jsFCellString_MakeTrimmedRight(self, state) jsFCellString_MakeTrimmedRight_(self, state)
#define jsFCellString_EqualSS(self, s, len) jsFCellString_EqualSS_(self, s, len)
#define jsFCellString_EqualCS(self, s) jsFCellString_EqualCS_(self, s)
#define jsFState_NewCellFixedStringCS(self, s) jsFState_NewCellFixedStringCS_(self, s)
#define jsFState_NewCellFixedStringCSA(self, s) jsFState_NewCellFixedStringCSA_(self, s)
#define jsFState_NewCellFixedStringFS(self, s) jsFState_NewCellFixedStringFS_(self, s)
#define jsFState_NewCellFixedStringFCS(self, s) jsFState_NewCellFixedStringFCS_(self, s)
#define jsFState_NewCellStringCS(self, s) jsFState_NewCellStringCS_(self, s)
#define jsFState_NewCellStringCSA(self, s) jsFState_NewCellStringCSA_(self, s)
#endif
/* }}} */

/* gc cell (double) */

struct jsFCellNumberDouble_ {
    jsFCell b;
    sii_double fDouble;
};

/* gc cell (lambda) */

/* for 'arguments' object */
#define jsFLocalVarSpecTable_ACTIVATION_OBJECT_OFFSET 1

struct jsFLocalVarSpec_ {
    sii_int fLocalVarID;
    jsFCellString *fLocalVarName;
    sii_int fLocalVarType;
    sii_int fLocalVarFunctionValue;
};
typedef struct jsFLocalVarSpec_ jsFLocalVarSpec;

struct jsFLocalVarSpecTable_ {
    jsFLocalVarSpec *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFLocalVarSpecTable_ jsFLocalVarSpecTable;

struct jsFCellLambda_ {
    jsFCell b;
    jsFWormTable fConstantTable;
    jsFLocalVarSpecTable fLocalVarSpecTable;
    sii_int fNFormalParams;
    jsFExecContext_EType fContextType;
    jsFWormTable fLambdaTable;
    jsFCodeBuffer fCodeBuffer;
    jsFPropertyInlineCacheEntry *fPropertyInlineCacheTable;
    jsFExceptionHandlerTable fExceptionHandlerTable;
    sii_int fNVarSlots;
    jsFCellString *fSourceCode;
#ifdef SII_CONFIG_JS_USE_JIT
    jsFCodeWord *fIRBuffer;
    sii_int fIRBufferLength;
    jsFNativeFunction fJITFunction;
#endif
#ifdef SII_CONFIG_JS_USE_TRACE
    jsFCellString *fTraceName;
#endif
#ifdef SII_CONFIG_DEBUG
    jsFCellString *fDebugName;
    jsFCellLambda *fDebugNextLambda;  /* for the list of all generated lambda */
    jsFCellString *fDebugSourceName;
#endif
};

#ifdef SII_CONFIG_DEBUG
void jsFCellLambda_DebugDumpCodeAll(jsFCellLambda *self);
void jsFCellLambda_DebugDumpCode(jsFCellLambda *self);
#endif

/* layout info bag */

struct jsFLayoutInfoBag_ {
    sii_int fGeneration;
    FList fList;
};

#ifdef SII_CONFIG_DEBUG
void jsFLayoutInfoBag_DebugDumpTree(jsFLayoutInfoBag *self);
#endif

/* gc cell (object) */

#define jsFPropertyTable_INVALID_INDEX (-1)

#define jsFProperty_FLAG_NONE           0x0000
#define jsFProperty_FLAG_READONLY       0x0001
#define jsFProperty_FLAG_DONTENUM       0x0002
#define jsFProperty_FLAG_DONTDELETE     0x0004
#define jsFProperty_FLAG_GETTERSETTER   0x0008
#define jsFProperty_FLAG_ARRAYLENGTH    0x0010
#define jsFProperty_FLAG_HOSTEMBEDDED   0x0020

typedef sii_bool (*jsFNativeFunctionProc)(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

struct jsFCellGetterSetter_ {
    jsFCell b;
    jsFCellFunction *fGetter;
    jsFCellFunction *fSetter;
};

/* {{{ */
jsFCellGetterSetter *jsFState_NewCellGetterSetter(jsFState *self);
/* }}} */

typedef struct jsFProperty_ jsFProperty;
struct jsFProperty_ {
    sii_int fPropFlag;
    jsFCellString *fPropName;
    jsFValue fPropValue;
    sii_int fNext;
};

#define jsFPropertyTable_HASH_SIZE 8

struct jsFPropertyTable_ {
    sii_int fBufferSize;
    sii_int fCurrentLength;
    sii_int fNDeletedSlots;
    sii_int fHashTable[jsFPropertyTable_HASH_SIZE];
    jsFProperty fBuffer[1]; /* Must be tail because it's variable length. */
};
typedef struct jsFPropertyTable_ jsFPropertyTable;

struct jsFPropertyTableIter_ {
    sii_int fIndex;
};
typedef struct jsFPropertyTableIter_ jsFPropertyTableIter;

/* {{{ */
sii_int jsFPropertyTable_FindPropertyIndex(jsFPropertyTable *self, jsFCellString *in_name);
jsFProperty *jsFPropertyTable_FindProperty(jsFPropertyTable *self, jsFCellString *in_name, sii_int *out_index);
void jsFPropertyTable_DeleteProperty(jsFPropertyTable *self, sii_int in_index);
/* }}} */

/* property ref */

struct jsFOwnPropertyRef_vtbl_ {
    jsFValue (*get)(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
    sii_bool (*put)(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
    sii_bool (*delete_)(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
};
typedef struct jsFOwnPropertyRef_vtbl_ jsFOwnPropertyRef_vtbl;

struct jsFOwnPropertyRef_ {
    SII_ROM jsFOwnPropertyRef_vtbl *v;
    jsFCellObject *fPropertyOwner;
    union {
        jsFCellString *String;
        sii_word Integer;
    } uKey;
    union {
        jsFProperty *Property;
        jsFValue Value;
    } uHolder;
    sii_int fPropertyFlag;
    sii_int fPropertyIndex;
};

struct jsFPropertyRef_ {
    jsFOwnPropertyRef_vtbl v;
    sii_int fPropertyIndexForGet;
    jsFOwnPropertyRef fOwnPropertyRef[2];
};

/* {{{ */
jsFValue jsFOwnPropertyRef__GetUndefined(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__DeleteNone(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__VariableAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
/* }}} */

#define jsFPropertyRef_QueryTargetObject_(self) ((self)->fOwnPropertyRef[0].fPropertyOwner)

#ifdef SII_CONFIG_DEBUG
jsFCellObject *jsFPropertyRef_QueryTargetObject(jsFPropertyRef *self);
#else
#define jsFPropertyRef_QueryTargetObject(self) jsFPropertyRef_QueryTargetObject_(self)
#endif

struct jsFObjectClass_ {
    SII_ROM jsFObjectClass *fParentClass;
    SII_ROM sii_wchar *fClassName;
};

struct jsFCellObject_vtbl_ {
    jsFCell_vtbl b;
    jsFPropertyRef_EError (*getOwnRef)(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
    jsFPropertyRef_EError (*getOwnRefK)(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
    sii_bool (*defaultValue)(jsFCellObject *self, jsFState *in_js);
    sii_bool (*construct)(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
    sii_bool (*call)(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
    jsFState_EError (*execProgress)(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
    jsFCellObject *(*initialPrototype)(jsFCellObject *self, jsFState *in_js);
    sii_bool (*enumeratePropertyName)(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype);
    sii_bool (*hasInstance)(jsFCellObject *self, jsFState *in_js, jsFValue in_value, sii_bool *out_result);
    sii_opaque (*getEqValue)(jsFCellObject *self, jsFState *in_js);
    SII_ROM jsFObjectClass *objectClass;
};
typedef struct jsFCellObject_vtbl_ jsFCellObject_vtbl;

struct jsFCellObject_ {
    jsFCell b;
    jsFCellObject *fPrototype;
    jsFLayoutInfo *fLayoutInfo;
    jsFPropertyTable *fPropertyTable;
};

#define jsFValueObject__PrimitiveToNumber jsFValue__PrimitiveToNumber
#define jsFValueObject__PrimitiveToString jsFValue__PrimitiveToString
#define jsFCellObject__ValueVTable { jsFValue_TYPE_OBJECT, jsFValueObject__BooleanValueOf, jsFValueObject__PrimitiveToNumber, jsFValueObject__PrimitiveToString, jsFValueObject__ToObject, }
#define jsFCellObject__Construct sii_nil
#define jsFCellObject__Call sii_nil
#define jsFCellObject__ExecProgress sii_nil
#define jsFCellObject__GetEqValue sii_nil

sii_bool jsFCellObject_Initialize(jsFCellObject *self, jsFState *in_js);
jsFPropertyRef_EError jsFCellObject_GetRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref);
jsFPropertyRef_EError jsFCellObject_GetRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref);
jsFPropertyRef_EError jsFCellObject_HasProperty(jsFCellObject *self, jsFState *in_js, jsFValue in_propname);
jsFValue jsFCellObject_Get(jsFCellObject *self, jsFState *in_js, jsFValue in_propname);
sii_bool jsFCellObject_AddNativeMethod(jsFCellObject *self, jsFState *in_js, sii_int in_ident_id, jsFNativeFunctionProc in_proc, sii_int in_len_prop);
sii_bool jsFCellObject_AddProperty(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, jsFValue in_value);
sii_bool jsFCellObject_AddPropertyProgressive(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_int in_flag);
sii_bool jsFCellObject_AddProgressiveMethod(jsFCellObject *self, jsFState *in_js, sii_int in_ident_id, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_len_prop);
sii_bool jsFCellObject_BelongsToClass(jsFCellObject *self, SII_ROM jsFObjectClass *in_class);

sii_bool jsFValueObject__BooleanValueOf(jsFValue self);
jsFValue jsFValueObject__ToObject(jsFValue self, jsFState *in_js);
void jsFCellObject__Tidy(jsFCell *self, jsFGlobalState *in_gs);
sii_int jsFCellObject__CountChildCells(jsFCell *self);
jsFCell **jsFCellObject__GetNthField(jsFCell *self, sii_int in_n);
jsFPropertyRef_EError jsFCellObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
jsFPropertyRef_EError jsFCellObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
sii_bool jsFCellObject__DefaultValue(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFCellObject__InitialPrototype(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellObject__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype);
sii_bool jsFCellObject__HasInstance(jsFCellObject *self, jsFState *in_js, jsFValue in_value, sii_bool *out_result);

#define jsFCellObject_v_(self) sii_down_cast(SII_ROM jsFCellObject_vtbl *, (self)->b.v)
#define jsFCellObject_GetOwnRef_(self, js, propname, ownpropref) ((*jsFCellObject_v(self)->getOwnRef)((self), (js), (propname), (ownpropref)))
#define jsFCellObject_GetOwnRefK_(self, js, propname, ownpropref) ((*jsFCellObject_v(self)->getOwnRefK)((self), (js), (propname), (ownpropref)))
#define jsFCellObject_EnumeratePropertyName_(self, js, property_nameset, keys_prototype) ((*jsFCellObject_v(self)->enumeratePropertyName)((self), (js), (property_nameset), (keys_prototype)))
#define jsFCellObject_HasInstance_(self, js, value, result) ((*jsFCellObject_v(self)->hasInstance)((self), (js), (value), (result)))
#define jsFCellObject_DeleteProperty_(self, index) jsFPropertyTable_DeleteProperty((self)->fPropertyTable, (index))
#define jsFCellObject_AddPropertyObject_(self, js, name, flag, o) jsFCellObject_AddProperty(self, js, name, flag, jsFValue_ValueOfObject(o))
#define jsFCellObject_ObjectClass_(self) sii_const_cast(jsFObjectClass *, (jsFCellObject_v(self)->objectClass))
#define jsFCellObject_FindPropertyIndex_(self, name) ((self)->fPropertyTable ? jsFPropertyTable_FindPropertyIndex((self)->fPropertyTable, name) : jsFPropertyTable_INVALID_INDEX)
#ifdef SII_CONFIG_DEBUG
SII_ROM jsFCellObject_vtbl *jsFCellObject_v(jsFCellObject *self);
jsFPropertyRef_EError jsFCellObject_GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
jsFPropertyRef_EError jsFCellObject_GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
sii_bool jsFCellObject_EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype);
sii_bool jsFCellObject_HasInstance(jsFCellObject *self, jsFState *in_js, jsFValue in_value, sii_bool *out_result);
void jsFCellObject_DeleteProperty(jsFCellObject *self, sii_int in_index);
sii_bool jsFCellObject_AddPropertyObject(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, jsFCellObject *in_object);
jsFObjectClass *jsFCellObject_ObjectClass(jsFCellObject *self);
sii_int jsFCellObject_FindPropertyIndex(jsFCellObject *self, jsFCellString *in_name);
#else
#define jsFCellObject_v(self) jsFCellObject_v_(self)
#define jsFCellObject_GetOwnRef(self, js, propname, ownpropref) jsFCellObject_GetOwnRef_(self, js, propname, ownpropref)
#define jsFCellObject_GetOwnRefK(self, js, propname, ownpropref) jsFCellObject_GetOwnRefK_(self, js, propname, ownpropref)
#define jsFCellObject_EnumeratePropertyName(self, js, property_nameset, keys_prototype) jsFCellObject_EnumeratePropertyName_(self, js, property_nameset, keys_prototype)
#define jsFCellObject_HasInstance(self, js, value, result) jsFCellObject_HasInstance_(self, js, value, result)
#define jsFCellObject_DeleteProperty(self, prop) jsFCellObject_DeleteProperty_(self, prop)
#define jsFCellObject_AddPropertyObject(self, js, name, flag, o) jsFCellObject_AddPropertyObject_(self, js, name, flag, o)
#define jsFCellObject_ObjectClass(self) jsFCellObject_ObjectClass_(self)
#define jsFCellObject_FindPropertyIndex(self, name) jsFCellObject_FindPropertyIndex_(self, name)
#endif

extern SII_ROM jsFObjectClass jsFCellObject_gClass;
extern SII_ROM jsFObjectClass jsFCellVariable_gClass;
extern SII_ROM jsFObjectClass jsFCellGlobal_gClass;
extern SII_ROM jsFObjectClass jsFCellLocal_gClass;
extern SII_ROM jsFObjectClass jsFCellArgument_gClass;
extern SII_ROM jsFObjectClass jsFCellObjectObject_gClass;
extern SII_ROM jsFObjectClass jsFCellDateObject_gClass;
extern SII_ROM jsFObjectClass jsFCellRegExpObject_gClass;
extern SII_ROM jsFObjectClass jsFCellStringObject_gClass;
extern SII_ROM jsFObjectClass jsFCellBooleanObject_gClass;
extern SII_ROM jsFObjectClass jsFCellNumberObject_gClass;
extern SII_ROM jsFObjectClass jsFCellErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellEvalErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellRangeErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellRefErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellSyntaxErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellTypeErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellURIErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellArrayObject_gClass;
extern SII_ROM jsFObjectClass jsFCellFunction_gClass;
extern SII_ROM jsFObjectClass jsFCellFunctionLambda_gClass;
extern SII_ROM jsFObjectClass jsFCellFunctionNative_gClass;
extern SII_ROM jsFObjectClass jsFCellFunctionProgressive_gClass;
extern SII_ROM jsFObjectClass jsFCellFunctionProgressiveF_gClass;

#define jsFCellObject_MatchesClass_(self, in_class) (jsFCellObject_ObjectClass(self) == (in_class))
#define jsFValue_MatchesClass_(self, in_class) (jsFValue_IsObject(self) && jsFCellObject_MatchesClass(jsFValue_GetObject(self), in_class))
#define jsFValue_BelongsToClass_(self, in_class) (jsFValue_IsObject(self) && jsFCellObject_BelongsToClass(jsFValue_GetObject(self), (in_class)))

#define jsFCellObject_BelongsToVariableClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellVariable_gClass)
#define jsFValue_BelongsToVariableClass_(self) jsFValue_BelongsToClass(self, &jsFCellVariable_gClass)
#ifdef SII_CONFIG_LOOM
#define jsFCellObject_BelongsToGlobalClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellGlobal_gClass)
#define jsFValue_BelongsToGlobalClass_(self) jsFValue_BelongsToClass(self, &jsFCellGlobal_gClass)
#else
#define jsFCellObject_BelongsToGlobalClass_(self) jsFCellObject_MatchesClass(self, &jsFCellGlobal_gClass)
#define jsFValue_BelongsToGlobalClass_(self) jsFValue_MatchesClass(self, &jsFCellGlobal_gClass)
#endif /* end SII_CONFIG_LOOM */
#define jsFCellObject_BelongsToLocalClass_(self) jsFCellObject_MatchesClass(self, &jsFCellLocal_gClass)
#define jsFValue_BelongsToLocalClass_(self) jsFValue_MatchesClass(self, &jsFCellLocal_gClass)

#define jsFCellObject_BelongsToFunctionClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellFunction_gClass)
#define jsFValue_BelongsToFunctionClass_(self) jsFValue_BelongsToClass(self, &jsFCellFunction_gClass)
#define jsFCellObject_BelongsToFunctionLambdaClass_(self) jsFCellObject_MatchesClass(self, &jsFCellFunctionLambda_gClass)
#define jsFValue_BelongsToFunctionLambdaClass_(self) jsFValue_MatchesClass(self, &jsFCellFunctionLambda_gClass)
#define jsFCellObject_BelongsToFunctionNativeClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellFunctionNative_gClass)
#define jsFValue_BelongsToFunctionNativeClass_(self) jsFValue_BelongsToClass(self, &jsFCellFunctionNative_gClass)
#define jsFCellObject_BelongsToFunctionProgressiveClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellFunctionProgressive_gClass)
#define jsFValue_BelongsToFunctionProgressiveClass_(self) jsFValue_BelongsToClass(self, &jsFCellFunctionProgressive_gClass)
#define jsFCellObject_BelongsToFunctionProgressiveFClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellFunctionProgressiveF_gClass)
#define jsFValue_BelongsToFunctionProgressiveFClass_(self) jsFValue_BelongsToClass(self, &jsFCellFunctionProgressiveF_gClass)

#define jsFCellObject_BelongsToArgumentClass_(self) jsFCellObject_MatchesClass(self, &jsFCellArgument_gClass)
#define jsFValue_BelongsToArgumentClass_(self) jsFValue_MatchesClass(self, &jsFCellArgument_gClass)
#define jsFCellObject_BelongsToObjectClass_(self) jsFCellObject_MatchesClass(self, &jsFCellObjectObject_gClass)
#define jsFValue_BelongsToObjectClass_(self) jsFValue_MatchesClass(self, &jsFCellObjectObject_gClass)
#define jsFCellObject_BelongsToDateClass_(self) jsFCellObject_MatchesClass(self, &jsFCellDateObject_gClass)
#define jsFValue_BelongsToDateClass_(self) jsFValue_MatchesClass(self, &jsFCellDateObject_gClass)
#define jsFCellObject_BelongsToRegExpClass_(self) jsFCellObject_MatchesClass(self, &jsFCellRegExpObject_gClass)
#define jsFValue_BelongsToRegExpClass_(self) jsFValue_MatchesClass(self, &jsFCellRegExpObject_gClass)
#define jsFCellObject_BelongsToStringClass_(self) jsFCellObject_MatchesClass(self, &jsFCellStringObject_gClass)
#define jsFValue_BelongsToStringClass_(self) jsFValue_MatchesClass(self, &jsFCellStringObject_gClass)
#define jsFCellObject_BelongsToBooleanClass_(self) jsFCellObject_MatchesClass(self, &jsFCellBooleanObject_gClass)
#define jsFValue_BelongsToBooleanClass_(self) jsFValue_MatchesClass(self, &jsFCellBooleanObject_gClass)
#define jsFCellObject_BelongsToNumberClass_(self) jsFCellObject_MatchesClass(self, &jsFCellNumberObject_gClass)
#define jsFValue_BelongsToNumberClass_(self) jsFValue_MatchesClass(self, &jsFCellNumberObject_gClass)
#define jsFCellObject_BelongsToErrorClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellErrorObject_gClass)
#define jsFValue_BelongsToErrorClass_(self) jsFValue_BelongsToClass(self, &jsFCellErrorObject_gClass)
#define jsFCellObject_BelongsToEvalErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellEvalErrorObject_gClass)
#define jsFValue_BelongsToEvalErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellEvalErrorObject_gClass)
#define jsFCellObject_BelongsToRangeErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellRangeErrorObject_gClass)
#define jsFValue_BelongsToRangeErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellRangeErrorObject_gClass)
#define jsFCellObject_BelongsToRefErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellRefErrorObject_gClass)
#define jsFValue_BelongsToRefErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellRefErrorObject_gClass)
#define jsFCellObject_BelongsToSyntaxErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellSyntaxErrorObject_gClass)
#define jsFValue_BelongsToSyntaxErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellSyntaxErrorObject_gClass)
#define jsFCellObject_BelongsToTypeErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellTypeErrorObject_gClass)
#define jsFValue_BelongsToTypeErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellTypeErrorObject_gClass)
#define jsFCellObject_BelongsToURIErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellURIErrorObject_gClass)
#define jsFValue_BelongsToURIErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellURIErrorObject_gClass)
#define jsFCellObject_BelongsToArrayClass_(self) jsFCellObject_MatchesClass(self, &jsFCellArrayObject_gClass)
#define jsFValue_BelongsToArrayClass_(self) jsFValue_MatchesClass(self, &jsFCellArrayObject_gClass)
/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellObject_MatchesClass(jsFCellObject *self, SII_ROM jsFObjectClass *in_class);
sii_bool jsFValue_MatchesClass(jsFValue self, SII_ROM jsFObjectClass *in_class);
sii_bool jsFValue_BelongsToClass(jsFValue self, SII_ROM jsFObjectClass *in_class);

sii_bool jsFCellObject_BelongsToVariableClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToVariableClass(jsFValue self);
sii_bool jsFCellObject_BelongsToGlobalClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToGlobalClass(jsFValue self);
sii_bool jsFCellObject_BelongsToLocalClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToLocalClass(jsFValue self);

sii_bool jsFCellObject_BelongsToFunctionClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionClass(jsFValue self);
sii_bool jsFCellObject_BelongsToFunctionLambdaClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionLambdaClass(jsFValue self);
sii_bool jsFCellObject_BelongsToFunctionNativeClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionNativeClass(jsFValue self);
sii_bool jsFCellObject_BelongsToFunctionProgressiveClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionProgressiveClass(jsFValue self);
sii_bool jsFCellObject_BelongsToFunctionProgressiveFClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionProgressiveFClass(jsFValue self);

sii_bool jsFCellObject_BelongsToArgumentClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToArgumentClass(jsFValue self);
sii_bool jsFCellObject_BelongsToObjectClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToObjectClass(jsFValue self);
sii_bool jsFCellObject_BelongsToDateClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToDateClass(jsFValue self);
sii_bool jsFCellObject_BelongsToRegExpClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToRegExpClass(jsFValue self);
sii_bool jsFCellObject_BelongsToStringClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToStringClass(jsFValue self);
sii_bool jsFCellObject_BelongsToBooleanClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToBooleanClass(jsFValue self);
sii_bool jsFCellObject_BelongsToNumberClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToNumberClass(jsFValue self);
sii_bool jsFCellObject_BelongsToErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToEvalErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToEvalErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToRangeErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToRangeErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToRefErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToRefErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToSyntaxErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToSyntaxErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToTypeErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToTypeErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToURIErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToURIErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToArrayClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToArrayClass(jsFValue self);
#else
#define jsFCellObject_MatchesClass(self, in_class) jsFCellObject_MatchesClass_(self, in_class)
#define jsFValue_MatchesClass(self, in_class) jsFValue_MatchesClass_(self, in_class)
#define jsFValue_BelongsToClass(self, in_class) jsFValue_BelongsToClass_(self, in_class)

#define jsFCellObject_BelongsToVariableClass(self) jsFCellObject_BelongsToVariableClass_(self)
#define jsFValue_BelongsToVariableClass(self) jsFValue_BelongsToVariableClass_(self)
#define jsFCellObject_BelongsToGlobalClass(self) jsFCellObject_BelongsToGlobalClass_(self)
#define jsFValue_BelongsToGlobalClass(self) jsFValue_BelongsToGlobalClass_(self)
#define jsFCellObject_BelongsToLocalClass(self) jsFCellObject_BelongsToLocalClass_(self)
#define jsFValue_BelongsToLocalClass(self) jsFValue_BelongsToLocalClass_(self)

#define jsFCellObject_BelongsToFunctionClass(self) jsFCellObject_BelongsToFunctionClass_(self)
#define jsFValue_BelongsToFunctionClass(self) jsFValue_BelongsToFunctionClass_(self)
#define jsFCellObject_BelongsToFunctionLambdaClass(self) jsFCellObject_BelongsToFunctionLambdaClass_(self)
#define jsFValue_BelongsToFunctionLambdaClass(self) jsFValue_BelongsToFunctionLambdaClass_(self)
#define jsFCellObject_BelongsToFunctionNativeClass(self) jsFCellObject_BelongsToFunctionNativeClass_(self)
#define jsFValue_BelongsToFunctionNativeClass(self) jsFValue_BelongsToFunctionNativeClass_(self)
#define jsFCellObject_BelongsToFunctionProgressiveClass(self) jsFCellObject_BelongsToFunctionProgressiveClass_(self)
#define jsFValue_BelongsToFunctionProgressiveClass(self) jsFValue_BelongsToFunctionProgressiveClass_(self)
#define jsFCellObject_BelongsToFunctionProgressiveFClass(self) jsFCellObject_BelongsToFunctionProgressiveFClass_(self)
#define jsFValue_BelongsToFunctionProgressiveFClass(self) jsFValue_BelongsToFunctionProgressiveFClass_(self)

#define jsFCellObject_BelongsToArgumentClass(self) jsFCellObject_BelongsToArgumentClass_(self)
#define jsFValue_BelongsToArgumentClass(self) jsFValue_BelongsToArgumentClass_(self)
#define jsFCellObject_BelongsToObjectClass(self) jsFCellObject_BelongsToObjectClass_(self)
#define jsFValue_BelongsToObjectClass(self) jsFValue_BelongsToObjectClass_(self)
#define jsFCellObject_BelongsToDateClass(self) jsFCellObject_BelongsToDateClass_(self)
#define jsFValue_BelongsToDateClass(self) jsFValue_BelongsToDateClass_(self)
#define jsFCellObject_BelongsToRegExpClass(self) jsFCellObject_BelongsToRegExpClass_(self)
#define jsFValue_BelongsToRegExpClass(self) jsFValue_BelongsToRegExpClass_(self)
#define jsFCellObject_BelongsToStringClass(self) jsFCellObject_BelongsToStringClass_(self)
#define jsFValue_BelongsToStringClass(self) jsFValue_BelongsToStringClass_(self)
#define jsFCellObject_BelongsToBooleanClass(self) jsFCellObject_BelongsToBooleanClass_(self)
#define jsFValue_BelongsToBooleanClass(self) jsFValue_BelongsToBooleanClass_(self)
#define jsFCellObject_BelongsToNumberClass(self) jsFCellObject_BelongsToNumberClass_(self)
#define jsFValue_BelongsToNumberClass(self) jsFValue_BelongsToNumberClass_(self)
#define jsFCellObject_BelongsToErrorClass(self) jsFCellObject_BelongsToErrorClass_(self)
#define jsFValue_BelongsToErrorClass(self) jsFValue_BelongsToErrorClass_(self)
#define jsFCellObject_BelongsToEvalErrorClass(self) jsFCellObject_BelongsToEvalErrorClass_(self)
#define jsFValue_BelongsToEvalErrorClass(self) jsFValue_BelongsToEvalErrorClass_(self)
#define jsFCellObject_BelongsToRangeErrorClass(self) jsFCellObject_BelongsToRangeErrorClass_(self)
#define jsFValue_BelongsToRangeErrorClass(self) jsFValue_BelongsToRangeErrorClass_(self)
#define jsFCellObject_BelongsToRefErrorClass(self) jsFCellObject_BelongsToRefErrorClass_(self)
#define jsFValue_BelongsToRefErrorClass(self) jsFValue_BelongsToRefErrorClass_(self)
#define jsFCellObject_BelongsToSyntaxErrorClass(self) jsFCellObject_BelongsToSyntaxErrorClass_(self)
#define jsFValue_BelongsToSyntaxErrorClass(self) jsFValue_BelongsToSyntaxErrorClass_(self)
#define jsFCellObject_BelongsToTypeErrorClass(self) jsFCellObject_BelongsToTypeErrorClass_(self)
#define jsFValue_BelongsToTypeErrorClass(self) jsFValue_BelongsToTypeErrorClass_(self)
#define jsFCellObject_BelongsToURIErrorClass(self) jsFCellObject_BelongsToURIErrorClass_(self)
#define jsFValue_BelongsToURIErrorClass(self) jsFValue_BelongsToURIErrorClass_(self)
#define jsFCellObject_BelongsToArrayClass(self) jsFCellObject_BelongsToArrayClass_(self)
#define jsFValue_BelongsToArrayClass(self) jsFValue_BelongsToArrayClass_(self)
#endif
/* }}} */

/* gc cell (object property enumerator) */

struct jsFCellObjectPropEnum_ {
    jsFCell b;
    jsFCellObject *fObject;
    jsFStringSet fPropertyNameSet;
    jsFStringSetIter fIter;
    sii_bool fAsKeys;
};

#define jsFCellObjectPropEnum_IterValid_(self) (jsFStringSet_IterValid(&(self)->fPropertyNameSet, &(self)->fIter))
#define jsFCellObjectPropEnum_IterPeek_(self) jsFStringSet_IterPeek(&(self)->fPropertyNameSet, &(self)->fIter)

/* {{{ */
jsFCellObjectPropEnum *jsFState_NewCellObjectPropEnum(jsFState *self, jsFCellObject *in_object, sii_bool in_as_keys);
sii_bool jsFCellObjectPropEnum_IterHead(jsFCellObjectPropEnum *self, jsFState *in_js);
void jsFCellObjectPropEnum_IterNext(jsFCellObjectPropEnum *self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellObjectPropEnum_IterValid(jsFCellObjectPropEnum *self);
jsFCellString *jsFCellObjectPropEnum_IterPeek(jsFCellObjectPropEnum *self);
#else
#define jsFCellObjectPropEnum_IterValid(self) jsFCellObjectPropEnum_IterValid_(self)
#define jsFCellObjectPropEnum_IterPeek(self) jsFCellObjectPropEnum_IterPeek_(self)
#endif
/* }}} */

/* gc cell (function object) */

#define jsFCellFunction_EXTRA_STACK_ITEMS 16

struct jsFCellFunction_vtbl_ {
    jsFCellObject_vtbl b;
    jsFCellObject *(*initialPrototypeProperty)(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag);
};
typedef struct jsFCellFunction_vtbl_ jsFCellFunction_vtbl;

struct jsFCellFunction_ {
    jsFCellObject b;
    jsFValue fPrototypeProperty;
    sii_int fPrototypePropertyFlag;
    jsFValue fLengthProperty;
    jsFLayoutInfo *fRootLayoutInfo;
	jsFValue fbpe;/*BYTES_PER_ELEMENT*/
};

#define jsFCellFunction__ValueVTable jsFCellObject__ValueVTable
void jsFCellFunction__Tidy(jsFCell *self, jsFGlobalState *in_gs);
#define jsFCellFunction__DefaultValue jsFCellObject__DefaultValue
#define jsFCellFunction__Construct jsFCellObject__Construct
#define jsFCellFunction__Call jsFCellObject__Call
#define jsFCellFunction__ExecProgress jsFCellObject__ExecProgress
#define jsFCellFunction__InitialPrototype jsFCellObject__InitialPrototype
#define jsFCellFunction__GetEqValue jsFCellObject__GetEqValue

#define jsFCellFunction_v_(self) sii_down_cast(SII_ROM jsFCellFunction_vtbl *, (self)->b.b.v)
#define jsFCellFunction_InitialPrototypeProperty_(self, js, flagp) ((*jsFCellFunction_v(self)->initialPrototypeProperty)((self), (js), (flagp)))

/* {{{ */
jsFCellObject *jsFCellFunction__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag);
sii_int jsFCellFunction__CountChildCells(jsFCell *self);
jsFCell **jsFCellFunction__GetNthField(jsFCell *self, sii_int in_n);
jsFPropertyRef_EError jsFCellFunction__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
jsFPropertyRef_EError jsFCellFunction__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
sii_bool jsFCellFunction__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype);
sii_bool jsFCellFunction__HasInstance(jsFCellObject *self, jsFState *in_js, jsFValue in_value, sii_bool *out_result);
sii_bool jsFCellFunction_AddDelayedPrototypeProperty(jsFCellFunction *self, jsFState *in_js);
sii_bool jsFCellFunction_IsApplicableToString(jsFCellObject *self);
sii_bool jsFCellFunction_IsApplicableToNumber(jsFCellObject *self);
#ifdef SII_CONFIG_DEBUG
SII_ROM jsFCellFunction_vtbl *jsFCellFunction_v(jsFCellFunction *self);
jsFCellObject *jsFCellFunction_InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag);
#else
#define jsFCellFunction_v(self) jsFCellFunction_v_(self)
#define jsFCellFunction_InitialPrototypeProperty(self, js, flagp) jsFCellFunction_InitialPrototypeProperty_(self, js, flagp)
#endif
/* }}} */

struct jsFFunctionScopeChain_ {
    sii_int fCurrentLength;
#ifdef SII_CONFIG_DEBUG
    sii_int fBufferSize;
#endif
    jsFCellObject *fBuffer[1]; /* It's variable length */
};
typedef struct jsFFunctionScopeChain_ jsFFunctionScopeChain;

struct jsFFunctionScopeChainIter_ {
    sii_int fIndex;
};
typedef struct jsFFunctionScopeChainIter_ jsFFunctionScopeChainIter;

struct jsFCellFunctionLambda_ {
    jsFCellFunction b;
    jsFCellLambda *fLambda;
    jsFFunctionScopeChain *fFunctionScopeChain;
    jsFFunctionScopeChain *fExtraFunctionScopeChain;
    jsFCellObject *fGlobalObjectOfDeclaredState;
};

/* {{{ */
jsFCellObject *jsFState_NewCellFunctionLambda(jsFState *self, jsFCellLambda *in_lambda);
sii_bool jsFCellFunctionLambda_EnsureFunctionScopeChainCapacity(jsFCellFunctionLambda *self, jsFState *in_js, sii_int in_n);
sii_bool jsFCellFunctionLambda_EnsureExtraFunctionScopeChainCapacity(jsFCellFunctionLambda *self, jsFState *in_js, sii_int in_n);
#define jsFCellFunctionLambda_AppendToExtraFunctionScopeChain_(self, o) ((self)->fExtraFunctionScopeChain->fBuffer[(self)->fExtraFunctionScopeChain->fCurrentLength++] = (o), sii_true)
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellFunctionLambda_AppendToExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFCellObject *in_object);
#else
#define jsFCellFunctionLambda_AppendToExtraFunctionScopeChain(self, o) jsFCellFunctionLambda_AppendToExtraFunctionScopeChain_(self, o)
#endif
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellFunctionLambda_DebugGetFirstLineNumber(jsFCellFunctionLambda *self, sii_int *out_linenum, sii_int *out_lineoffset);
#endif
/* }}} */

struct jsFCellFunctionNative_ {
    jsFCellFunction b;
    jsFNativeFunctionProc fCallProc;
    jsFNativeFunctionProc fConstructProc;
    sii_int fNameId;
};
typedef struct jsFCellFunctionNative_ jsFCellFunctionNative;

#define jsFCellFunctionNative__ValueVTable jsFCellFunction__ValueVTable
#define jsFCellFunctionNative__Tidy jsFCellFunction__Tidy
#define jsFCellFunctionNative__CountChildCells jsFCellFunction__CountChildCells
#define jsFCellFunctionNative__GetNthField jsFCellFunction__GetNthField
#define jsFCellFunctionNative__GetOwnRef jsFCellFunction__GetOwnRef
#define jsFCellFunctionNative__GetOwnRefK jsFCellFunction__GetOwnRefK
#define jsFCellFunctionNative__DefaultValue jsFCellFunction__DefaultValue
#define jsFCellFunctionNative__ExecProgress jsFCellFunction__ExecProgress
#define jsFCellFunctionNative__InitialPrototypeProperty jsFCellFunction__InitialPrototypeProperty
#define jsFCellFunctionNative__EnumeratePropertyName jsFCellFunction__EnumeratePropertyName
#define jsFCellFunctionNative__HasInstance jsFCellFunction__HasInstance
#define jsFCellFunctionNative__GetEqValue jsFCellFunction__GetEqValue

/* {{{ */
sii_bool jsFCellFunctionNative__Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellFunctionNative__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellFunctionNative_Initialize(jsFCellFunctionNative *self, jsFState *in_js, jsFNativeFunctionProc in_call_proc, jsFNativeFunctionProc in_construct_proc, sii_int in_name_id, sii_int in_len_prop);
jsFCellObject *jsFState_NewCellFunctionNative(jsFState *self, jsFNativeFunctionProc in_call_proc, jsFNativeFunctionProc in_construct_proc, sii_int in_name_id, sii_int in_len_prop);
/* }}} */

struct jsFCellFunctionProgressive_ {
    jsFCellFunction b;
    SII_ROM jsFNativeFunctionProc *fCallProcArray;
    SII_ROM jsFNativeFunctionProc *fConstructProcArray;
    sii_int fNameId;
};
typedef struct jsFCellFunctionProgressive_ jsFCellFunctionProgressive;

#define jsFCellFunctionProgressive__ValueVTable jsFCellFunction__ValueVTable
#define jsFCellFunctionProgressive__Tidy jsFCellFunction__Tidy
#define jsFCellFunctionProgressive__CountChildCells jsFCellFunction__CountChildCells
#define jsFCellFunctionProgressive__GetNthField jsFCellFunction__GetNthField
#define jsFCellFunctionProgressive__GetOwnRef jsFCellFunction__GetOwnRef
#define jsFCellFunctionProgressive__GetOwnRefK jsFCellFunction__GetOwnRefK
#define jsFCellFunctionProgressive__DefaultValue jsFCellFunction__DefaultValue
#define jsFCellFunctionProgressive__InitialPrototypeProperty jsFCellFunction__InitialPrototypeProperty
#define jsFCellFunctionProgressive__EnumeratePropertyName jsFCellFunction__EnumeratePropertyName
#define jsFCellFunctionProgressive__HasInstance jsFCellFunction__HasInstance
#define jsFCellFunctionProgressive__GetEqValue jsFCellFunction__GetEqValue

/* {{{ */
sii_bool jsFCellFunctionProgressive__Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellFunctionProgressive__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
jsFState_EError jsFCellFunctionProgressive__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
jsFCellObject *jsFCellFunctionProgressive__InitialPrototype(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellFunctionProgressive_Initialize(jsFCellFunctionProgressive *self, jsFState *in_js, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop);
jsFCellObject *jsFState_NewCellFunctionProgressive(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop);
jsFCellObject *jsFState_NewCellFunctionProgressiveInternal(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop);
/* }}} */

struct jsFCellFunctionProgressiveF_ {
    jsFCellFunctionProgressive b;
    jsFNativeFunctionProc fFinalizerOnException;
};
typedef struct jsFCellFunctionProgressiveF_ jsFCellFunctionProgressiveF;

/* {{{ */
#ifdef SII_CONFIG_LOOM
sii_bool jsFCellFunctionProgressiveF_Initialize(jsFCellFunctionProgressiveF *self, jsFState *in_js, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop, jsFNativeFunctionProc in_finalizer_on_exception);
#endif
jsFCellObject *jsFState_NewCellFunctionProgressiveF(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop, jsFNativeFunctionProc in_finalizer_on_exception);
/* }}} */

jsFCellObject *jsFState_NewCellEvalFunc(jsFState *self);

struct jsFCellVariable_ {
    jsFCellObject b;
};
typedef struct jsFCellVariable_ jsFCellVariable;

/* {{{ */
jsFPropertyRef_EError jsFCellVariable__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
jsFPropertyRef_EError jsFCellVariable__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
/* }}} */

/* gc cell (global object) */

struct jsFCellGlobal_ {
    jsFCellVariable b;
    sii_opaque fHostObject;
    sii_opaque fUserData;
};
typedef struct jsFCellGlobal_ jsFCellGlobal;

/* {{{ */
jsFCellObject *jsFState_NewCellGlobal(jsFState *self);
sii_bool jsFCellGlobal_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
void jsFCellGlobal_SetUserData(jsFCellGlobal *self, sii_opaque in_data);
sii_opaque jsFCellGlobal_PeekUserData(jsFCellGlobal *self);
void jsFCellGlobal_SetHostObject(jsFCellGlobal *self, sii_opaque in_host_obj);
sii_opaque jsFCellGlobal_PeekHostObject(jsFCellGlobal *self);
/* }}} */

/* gc cell ('Object') */

/* {{{ */
jsFCellObject *jsFState_NewCellObjectObject(jsFState *self, jsFLayoutInfo *in_layoutinfo);
/* }}} */

/* gc cell ('Function') */

struct jsFCellFunctionFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellFunctionFunc_ jsFCellFunctionFunc;

struct jsFCellFunctionProto_ {
    jsFCellFunctionNative b;
};
typedef struct jsFCellFunctionProto_ jsFCellFunctionProto;

jsFCellString *jsFState_NewFunctionExpressionSourceString(jsFState *self, jsFCellString *in_args, jsFCellString *in_body);

/* gc cell (Array) */

#define jsFCellArrayObject_DENSE_TO_SPARSE_THRESHOLD 1000000

#define jsFDenseArray_CHUNK_HOLDER_SIZE_MIN 2
#define jsFDenseArray_ITEM_PER_CHUNK        8
#define jsFDenseArray_CHUNK_SIZE            (jsFDenseArray_ITEM_PER_CHUNK * sii_sizeof(jsFValue))

#define jsFSparseArray_ITEM_PER_CHUNK 1000

#define jsFCellArrayObject_FLAG_DOING_TOSTRING  0x0001
#define jsFCellArrayObject_FLAG_SPARSE          0x0002

#define SII_JS_ARRAYINDEX_MAX (SII_DBL_POW_2_32 - 2)
#define SII_JS_ARRAYLENGTH_MAX (SII_DBL_POW_2_32 - 1)

/* NOTE: ArrayArgument is normalized integer value that is reasonable for array arguments */

struct jsFDenseArrayChunk_ {
    jsFValue fItem[jsFDenseArray_ITEM_PER_CHUNK];
};
typedef struct jsFDenseArrayChunk_ jsFDenseArrayChunk;

struct jsFDenseArray_ {
    jsFDenseArrayChunk **fChunkHolder;
    sii_word fChunkHolderLength;
    sii_word fAllocated;
};
typedef struct jsFDenseArray_ jsFDenseArray;

typedef struct jsFSparseArrayChunk_ jsFSparseArrayChunk;
struct jsFSparseArrayChunk_ {
    sii_word fKey;
    jsFSparseArrayChunk *fLeft;
    jsFSparseArrayChunk *fRight;
    jsFSparseArrayChunk *fNext;
    jsFValue fItems[jsFSparseArray_ITEM_PER_CHUNK];
};

struct jsFSparseArray_ {
    jsFSparseArrayChunk *fTop;
};
typedef struct jsFSparseArray_ jsFSparseArray;

struct jsFCellArrayObject_ {
    jsFCellObject b;
    sii_int fFlag;
    sii_word fLength;
    union {
        jsFDenseArray DenseArray;
        jsFSparseArray SparseArray;
    } u;
};

struct jsFCellArrayFunc_ {
    jsFCellFunctionNative b;
};
typedef struct jsFCellArrayFunc_ jsFCellArrayFunc;

struct jsFCellArrayProto_ {
    jsFCellArrayObject b;
};
typedef struct jsFCellArrayProto_ jsFCellArrayProto;

#define jsFCellArrayObject_IsSparse_(self) ((self)->fFlag & jsFCellArrayObject_FLAG_SPARSE)

/* {{{ */
jsFCellObject *jsFState_NewCellArrayObject(jsFState *self, sii_word in_size, jsFLayoutInfo *in_layoutinfo);
jsFCellObject *jsFState_NewCellArrayFunc(jsFState *self);
sii_bool jsFCellArrayFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellArrayProto(jsFState *self);
sii_bool jsFCellArrayProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFValue jsFCellArrayObject_GetByIndex(jsFCellObject *self, jsFState *in_js, sii_word in_index);
sii_bool jsFCellArrayObject_PutByIndex(jsFCellObject *self, jsFState *in_js, sii_word in_index, jsFValue in_value);
sii_bool jsFValue_PrimitiveToArrayIndex(jsFValue self, sii_word *out_index);
sii_bool jsFCellArrayObject_Shrink(jsFCellArrayObject *self, jsFState *in_js, sii_word in_length); 
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellArrayObject_IsSparse(jsFCellArrayObject *self);
#else
#define jsFCellArrayObject_IsSparse(self) jsFCellArrayObject_IsSparse_(self)
#endif
/* }}} */

struct jsFCellArrayObjectIter_ {
    sii_word fIndex;
    sii_word fSparseOffset;
    jsFSparseArrayChunk *fSparseChunk;
};
typedef struct jsFCellArrayObjectIter_ jsFCellArrayObjectIter;

sii_bool jsFDenseArray_IterHead(jsFDenseArray *self, sii_word in_length, jsFCellArrayObjectIter *out_iter);
sii_bool jsFSparseArray_IterHead(jsFSparseArray *self, sii_word in_length, jsFCellArrayObjectIter *out_iter);
sii_bool jsFDenseArray_IterNext(jsFDenseArray *self, sii_word in_length, jsFCellArrayObjectIter *inout_iter);
sii_bool jsFSparseArray_IterNext(jsFSparseArray *self, sii_word in_length, jsFCellArrayObjectIter *inout_iter);
#define jsFCellArrayObject_IterHead_(self, out_iter) (jsFCellArrayObject_IsSparse(self) ? jsFSparseArray_IterHead(&(self)->u.SparseArray, (self)->fLength, (out_iter)) : jsFDenseArray_IterHead(&(self)->u.DenseArray, (self)->fLength, (out_iter)))
#define jsFCellArrayObject_IterNext_(self, inout_iter) (jsFCellArrayObject_IsSparse(self) ? jsFSparseArray_IterNext(&(self)->u.SparseArray, (self)->fLength, (inout_iter)) : jsFDenseArray_IterNext(&(self)->u.DenseArray, (self)->fLength, (inout_iter)))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellArrayObject_IterHead(jsFCellArrayObject *self, jsFCellArrayObjectIter *out_iter);
sii_bool jsFCellArrayObject_IterNext(jsFCellArrayObject *self, jsFCellArrayObjectIter *inout_iter);
#else
#define jsFCellArrayObject_IterHead(self, out_iter) jsFCellArrayObject_IterHead_(self, out_iter)
#define jsFCellArrayObject_IterNext(self, out_iter) jsFCellArrayObject_IterNext_(self, out_iter)
#endif
sii_word jsFCellArrayObject_IterPeek(jsFCellArrayObject *self, jsFCellArrayObjectIter *in_iter, jsFValue *out_value);
/* }}} */

/* gc cell (Date) */

jsFCellObject *jsFState_NewCellDateObject(jsFState *self, FDateTime *in_datetime);
jsFCellObject *jsFState_NewCellDateObject2(jsFState *self);

/* gc cell (RegExp) */

struct jsFCellRegExpObject_ {
    jsFCellObject b;
    FJSRE *fRegExp;
    jsFValue fLastIndexProperty;
    jsFValue fSourceProperty;
    jsFValue fGlobalProperty;
    jsFValue fIgnoreCaseProperty;
    jsFValue fMultilineProperty;
    sii_int fErrorCode;
    sii_int fErrorOffset;
    SII_ROM jsFNativeFunctionProc *fCallProcArray;
};

/* {{{ */
jsFCellObject *jsFState_NewCellRegExpObject(jsFState *self, jsFCellString *in_pattern, jsFCellString *in_flags);
/* }}} */

/* gc cell (Error) */

#define jsFState_ERROR_NO_MESSAGE (-1)
#define jsFState_ERROR_PARAMINFO_MAX (1)
union jsFErrorParamInfo_ {
    jsFCellString *fString;
};
typedef union jsFErrorParamInfo_ jsFErrorParamInfo;

#define jsFCellErrorObject__ValueVTable jsFCellObject__ValueVTable
#define jsFCellErrorObject__GetOwnRef jsFCellObject__GetOwnRef
#define jsFCellErrorObject__GetOwnRefK jsFCellObject__GetOwnRefK
#define jsFCellErrorObject__DefaultValue jsFCellObject__DefaultValue
#define jsFCellErrorObject__Construct jsFCellObject__Construct
#define jsFCellErrorObject__Call jsFCellObject__Call
#define jsFCellErrorObject__ExecProgress jsFCellObject__ExecProgress
#define jsFCellErrorObject__EnumeratePropertyName jsFCellObject__EnumeratePropertyName
#define jsFCellErrorObject__HasInstance jsFCellObject__HasInstance
#define jsFCellErrorObject__GetEqValue jsFCellObject__GetEqValue

#ifdef SII_CONFIG_DEBUG

struct jsFDebugStackTraceInfo_ {
    jsFCellObject *fContextFunction;
    jsFExecContext_EType fContextType;
    sii_int fLineNumber;
    sii_int fLineOffset;
};
typedef struct jsFDebugStackTraceInfo_ jsFDebugStackTraceInfo;

#endif

struct jsFCellErrorObject_ {
    jsFCellObject b;
#ifdef SII_CONFIG_DEBUG
    jsFDebugStackTraceInfo *fStackTraceInfo;
    sii_int fStackTraceLength;
#endif
};
typedef struct jsFCellErrorObject_ jsFCellErrorObject;

/* {{{ */
#ifdef SII_CONFIG_DEBUG
void jsFCellErrorObject__Tidy(jsFCell *self, jsFGlobalState *in_gs);
sii_int jsFCellErrorObject__CountChildCells(jsFCell *self);
jsFCell **jsFCellErrorObject__GetNthField(jsFCell *self, sii_int in_n);
#else
#define jsFCellErrorObject__Tidy jsFCellObject__Tidy
#define jsFCellErrorObject__CountChildCells jsFCellObject__CountChildCells
#define jsFCellErrorObject__GetNthField jsFCellObject__GetNthField
#endif
jsFCellObject *jsFCellErrorObject__InitialPrototype(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellErrorObject_Initialize(jsFCellErrorObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellErrorObject(jsFState *self);
jsFCellString *jsFState_MakeErrorMessageString(jsFState *self, sii_wchar *in_format, sii_int in_len, jsFErrorParamInfo *in_errinfo);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellErrorObject_InitializeDebugTraceInfo(jsFCellErrorObject *self, jsFState *in_js);
#endif
/* }}} */


/* stack */

#define jsFStack_INIT_BUFSIZE 2048

struct jsFStack_ {
    jsFValue *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFStack_ jsFStack;

/*
 *  Ugh!: "(self)->fBuffer[(self)->fCurrentLength++]" becomes worse efficiency than "(self)->fBuffer[(self)->fCurrentLength], (self)->fCurrentLength++"
 *        on gcc -O2 (version 4.3.3). It's very mysterious...
 */
#define jsFStack_PushNumberNaN_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfNumberNaN(), (self)->fCurrentLength++))
#define jsFStack_PushNumberNegativeZero_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfNumberNegativeZero(), (self)->fCurrentLength++))
#define jsFStack_PushNumberInteger_(self, n, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfNumberInteger(n), (self)->fCurrentLength++))
#define jsFStack_PushValue_(self, val, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = (val), (self)->fCurrentLength++))
#define jsFStack_PushUndefined_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfUndefined(), (self)->fCurrentLength++))
#define jsFStack_PushNull_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfNull(), (self)->fCurrentLength++))
#define jsFStack_PushVoid_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfVoid(), (self)->fCurrentLength++))
#define jsFStack_PushBoolean_(self, b, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfBoolean(b), (self)->fCurrentLength++))
#define jsFStack_PushOpaque_(self, o, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfOpaque(o), (self)->fCurrentLength++))
#define jsFStack_PushObject_(self, o, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfObject(o), (self)->fCurrentLength++))
#define jsFStack_PushString_(self, s, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfString(s), (self)->fCurrentLength++))

#define jsFStack_GetAt_(self, idx) ((self)->fBuffer[(idx)])
#define jsFStack_GetAtNeg_(self, idx) ((self)->fBuffer[(self)->fCurrentLength + (idx)])
#define jsFStack_SetAt_(self, idx, v) ((void)((self)->fBuffer[(idx)] = (v)))
#define jsFStack_SetAtNeg_(self, idx, v) ((void)((self)->fBuffer[(self)->fCurrentLength + (idx)] = (v)))
#define jsFStack_Pop_(self) ((self)->fBuffer[--(self)->fCurrentLength])
#define jsFStack_Drop_(self) ((void)(--(self)->fCurrentLength))
#define jsFStack_SP_(self) ((self)->fCurrentLength)
#define jsFStack_GetStackAddress_(self) ((self)->fBuffer)
#define jsFStack_SetSP_(self, sp) ((void)((self)->fCurrentLength = (sp)))

/* {{{ */
sii_bool jsFStack_Initialize(jsFStack *self, jsFState *in_js);
void jsFStack_Finalize(jsFStack *self, jsFState *in_js);
sii_bool jsFStack_EnsureMoreCapacity(jsFStack *self, sii_int in_more_items, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
void jsFStack_Extend(jsFStack *self, jsFState *in_js);
void jsFStack_PushNumberNaN(jsFStack *self, jsFState *in_js);
void jsFStack_PushNumberNegativeZero(jsFStack *self, jsFState *in_js);
void jsFStack_PushNumberInteger(jsFStack *self, sii_int in_n, jsFState *in_js);
void jsFStack_PushValue(jsFStack *self, jsFValue in_val, jsFState *in_js);
void jsFStack_PushUndefined(jsFStack *self, jsFState *in_js);
void jsFStack_PushNull(jsFStack *self, jsFState *in_js);
void jsFStack_PushVoid(jsFStack *self, jsFState *in_js);
void jsFStack_PushBoolean(jsFStack *self, sii_bool in_b, jsFState *in_js);
void jsFStack_PushOpaque(jsFStack *self, sii_opaque in_o, jsFState *in_js);
void jsFStack_PushObject(jsFStack *self, jsFCellObject *in_o, jsFState *in_js);
void jsFStack_PushString(jsFStack *self, jsFCellString *in_s, jsFState *in_js);
jsFValue jsFStack_GetAt(jsFStack *self, sii_int in_idx);
jsFValue jsFStack_GetAtNeg(jsFStack *self, sii_int in_idx);
void jsFStack_SetAt(jsFStack *self, sii_int in_idx, jsFValue in_v);
void jsFStack_SetAtNeg(jsFStack *self, sii_int in_idx, jsFValue in_v);
jsFValue jsFStack_Pop(jsFStack *self);
void jsFStack_Drop(jsFStack *self);
sii_int jsFStack_SP(jsFStack *self);
jsFValue *jsFStack_GetStackAddress(jsFStack *self);
void jsFStack_SetSP(jsFStack *self, sii_int in_sp);
#else
#define jsFStack_PushNumberNaN(self, js) jsFStack_PushNumberNaN_(self, js)
#define jsFStack_PushNumberNegativeZero(self, js) jsFStack_PushNumberNegativeZero_(self, js)
#define jsFStack_PushNumberInteger(self, n, js) jsFStack_PushNumberInteger_(self, n, js)
#define jsFStack_PushValue(self, val, js) jsFStack_PushValue_(self, val, js)
#define jsFStack_PushUndefined(self, js) jsFStack_PushUndefined_(self, js)
#define jsFStack_PushNull(self, js) jsFStack_PushNull_(self, js)
#define jsFStack_PushVoid(self, js) jsFStack_PushVoid_(self, js)
#define jsFStack_PushBoolean(self, b, js) jsFStack_PushBoolean_(self, b, js)
#define jsFStack_PushOpaque(self, o, js) jsFStack_PushOpaque_(self, o, js)
#define jsFStack_PushObject(self, o, js) jsFStack_PushObject_(self, o, js)
#define jsFStack_PushString(self, s, js) jsFStack_PushString_(self, s, js)
#define jsFStack_GetAt(self, idx) jsFStack_GetAt_(self, idx)
#define jsFStack_GetAtNeg(self, idx) jsFStack_GetAtNeg_(self, idx)
#define jsFStack_SetAt(self, idx, v) jsFStack_SetAt_(self, idx, v)
#define jsFStack_SetAtNeg(self, idx, v) jsFStack_SetAtNeg_(self, idx, v)
#define jsFStack_Pop(self) jsFStack_Pop_(self)
#define jsFStack_Drop(self) jsFStack_Drop_(self)
#define jsFStack_SP(self) jsFStack_SP_(self)
#define jsFStack_GetStackAddress(self) jsFStack_GetStackAddress_(self)
#define jsFStack_SetSP(self, sp) jsFStack_SetSP_(self, sp)
#endif
#ifdef SII_CONFIG_DEBUG
void jsFStack_DebugDump(jsFStack *self);
#else
#define jsFStack_DebugDump(self) ((void)0)
#endif
/* }}} */

/* scope chain */

struct jsFScopeStack_ {
    jsFCellObject *fBuffer0[1];
    jsFCellObject **fBuffer1;
    sii_int fCurrentLength;
    sii_int fBufferSize;
};
typedef struct jsFScopeStack_ jsFScopeStack;

struct jsFScopeStackIter_ {
    sii_int fIndex;
    sii_bool fIsReverse;
};
typedef struct jsFScopeStackIter_ jsFScopeStackIter;

#define jsFScopeStack_Extend_(self, js) (((self)->fCurrentLength == (self)->fBufferSize) ? jsFScopeStack_ExtendX(self, js) : sii_true)
#define jsFScopeStack_Push_(self, js, item) (jsFScopeStack_Extend(self, js) ? ((self)->fCurrentLength < SII_ARRAYSIZE((self)->fBuffer0) ? ((self)->fBuffer0[(self)->fCurrentLength++] = (item), sii_true) : ((self)->fBuffer1[(self)->fCurrentLength++ - SII_ARRAYSIZE((self)->fBuffer0)] = (item), sii_true)) : sii_false)
#define jsFScopeStack_Pop_(self) ((void)(--(self)->fCurrentLength))
#define jsFScopeStack_Length_(self) ((self)->fCurrentLength)
#define jsFScopeStack_Shrink_(self, len) ((void)((self)->fCurrentLength = (len)))
#define jsFScopeStack_IterHead_(self, iter) ((void)((iter)->fIsReverse = sii_false, (iter)->fIndex = 0))
#define jsFScopeStack_IterTail_(self, iter) ((void)((iter)->fIsReverse = sii_false, (iter)->fIndex = (self)->fCurrentLength))
#define jsFScopeStack_IterRevHead_(self, iter) ((void)((iter)->fIsReverse = sii_true, (iter)->fIndex = (self)->fCurrentLength - 1))
#define jsFScopeStack_IterRevTail_(self, iter) ((void)((iter)->fIsReverse = sii_true, (iter)->fIndex = -1))
#define jsFScopeStack_IterValid_(self, iter) (((iter)->fIsReverse) ? (iter)->fIndex != -1 : (iter)->fIndex != (self)->fCurrentLength)
#define jsFScopeStack_IterPeek_(self, iter) ((iter)->fIndex < SII_ARRAYSIZE((self)->fBuffer0) ? (self)->fBuffer0[(iter)->fIndex] : (self)->fBuffer1[(iter)->fIndex - SII_ARRAYSIZE((self)->fBuffer0)])
#define jsFScopeStack_IterNext_(self, iter) ((void)(((iter)->fIsReverse) ? --(iter)->fIndex : ++(iter)->fIndex))

/* {{{ */
sii_bool jsFScopeStack_Initialize(jsFScopeStack *self, jsFState *in_js);
void jsFScopeStack_Finalize(jsFScopeStack *self, jsFState *in_js);
sii_bool jsFScopeStack_ExtendX(jsFScopeStack *self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFScopeStack_Extend(jsFScopeStack *self, jsFState *in_js);
sii_bool jsFScopeStack_Push(jsFScopeStack *self, jsFState *in_js, jsFCellObject *in_item);
void jsFScopeStack_Pop(jsFScopeStack *self);
sii_int jsFScopeStack_Length(jsFScopeStack *self);
void jsFScopeStack_Shrink(jsFScopeStack *self, sii_int in_len);
void jsFScopeStack_IterHead(jsFScopeStack *self, jsFScopeStackIter *out_iter);
void jsFScopeStack_IterTail(jsFScopeStack *self, jsFScopeStackIter *out_iter);
void jsFScopeStack_IterRevHead(jsFScopeStack *self, jsFScopeStackIter *out_iter);
void jsFScopeStack_IterRevTail(jsFScopeStack *self, jsFScopeStackIter *out_iter);
sii_bool jsFScopeStack_IterValid(jsFScopeStack *self, jsFScopeStackIter *in_iter);
jsFCellObject *jsFScopeStack_IterPeek(jsFScopeStack *self, jsFScopeStackIter *in_iter);
void jsFScopeStack_IterNext(jsFScopeStack *self, jsFScopeStackIter *inout_iter);
#else
#define jsFScopeStack_Extend(self, js) jsFScopeStack_Extend_(self, js)
#define jsFScopeStack_Push(self, js, item) jsFScopeStack_Push_(self, js, item)
#define jsFScopeStack_Pop(self) jsFScopeStack_Pop_(self)
#define jsFScopeStack_Length(self) jsFScopeStack_Length_(self)
#define jsFScopeStack_Shrink(self, len) jsFScopeStack_Shrink_(self, len)
#define jsFScopeStack_IterHead(self, iter) jsFScopeStack_IterHead_(self, iter)
#define jsFScopeStack_IterTail(self, iter) jsFScopeStack_IterTail_(self, iter)
#define jsFScopeStack_IterRevHead(self, iter) jsFScopeStack_IterRevHead_(self, iter)
#define jsFScopeStack_IterRevTail(self, iter) jsFScopeStack_IterRevTail_(self, iter)
#define jsFScopeStack_IterValid(self, iter) jsFScopeStack_IterValid_(self, iter)
#define jsFScopeStack_IterPeek(self, iter) jsFScopeStack_IterPeek_(self, iter)
#define jsFScopeStack_IterNext(self, iter) jsFScopeStack_IterNext_(self, iter)
#endif
/* }}} */

struct jsFScopeChain_ {
    jsFScopeStack fScopeStack;
};

struct jsFScopeChainIter_ {
    jsFScopeStackIter fScopeStackIter;
};
typedef struct jsFScopeChainIter_ jsFScopeChainIter;

#define jsFScopeChain_Pop_(self) jsFScopeStack_Pop(&(self)->fScopeStack)
#define jsFScopeChain_IterHead_(self, iter) jsFScopeStack_IterHead(&(self)->fScopeStack, &(iter)->fScopeStackIter)
#define jsFScopeChain_IterValid_(self, iter) jsFScopeStack_IterValid(&(self)->fScopeStack, &(iter)->fScopeStackIter)
#define jsFScopeChain_IterNext_(self, iter) jsFScopeStack_IterNext(&(self)->fScopeStack, &(iter)->fScopeStackIter)
#define jsFScopeChain_IterPeek_(self, iter) jsFScopeStack_IterPeek(&(self)->fScopeStack, &(iter)->fScopeStackIter)
#define jsFScopeChain_Length_(self) jsFScopeStack_Length(&(self)->fScopeStack)
#define jsFScopeChain_Shrink_(self, len) jsFScopeStack_Shrink(&(self)->fScopeStack, len)

/* {{{ */
sii_bool jsFScopeChain_Initialize(jsFScopeChain *self, jsFState *in_js);
void jsFScopeChain_Finalize(jsFScopeChain *self, jsFState *in_js);
jsFPropertyRef_EError jsFScopeChain_ResolveIdentifier(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref);
jsFValue jsFScopeChain_Get(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFValue *out_base_obj);
sii_bool jsFScopeChain_Put(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value);
sii_bool jsFScopeChain_GetRef(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref);
sii_bool jsFScopeChain_PushObject(jsFScopeChain *self, jsFState *in_js, jsFCellObject *in_o);
sii_bool jsFScopeChain_DeleteVariable(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname);
#ifdef SII_CONFIG_DEBUG
void jsFScopeChain_Pop(jsFScopeChain *self);
void jsFScopeChain_IterHead(jsFScopeChain *self, jsFScopeChainIter *out_iter);
sii_bool jsFScopeChain_IterValid(jsFScopeChain *self, jsFScopeChainIter *in_iter);
void jsFScopeChain_IterNext(jsFScopeChain *self, jsFScopeChainIter *inout_iter);
jsFCellObject *jsFScopeChain_IterPeek(jsFScopeChain *self, jsFScopeChainIter *in_iter);
sii_int jsFScopeChain_Length(jsFScopeChain *self);
void jsFScopeChain_Shrink(jsFScopeChain *self, sii_int in_len);
#else
#define jsFScopeChain_Pop(self) jsFScopeChain_Pop_(self)
#define jsFScopeChain_IterHead(self, iter) jsFScopeChain_IterHead_(self, iter)
#define jsFScopeChain_IterValid(self, iter) jsFScopeChain_IterValid_(self, iter)
#define jsFScopeChain_IterNext(self, iter) jsFScopeChain_IterNext_(self, iter)
#define jsFScopeChain_IterPeek(self, iter) jsFScopeChain_IterPeek_(self, iter)
#define jsFScopeChain_Length(self) jsFScopeChain_Length_(self)
#define jsFScopeChain_Shrink(self, len) jsFScopeChain_Shrink_(self, len)
#endif
/* }}} */

/* execution context (term used in JS spec; normally called frame) */

#define jsFExecContext_RETVAL_STACK (-1)
#define jsFExecContext_RETVAL_IGNORE (-2)
    /* special values for fReturnValueVarSlot */
#define jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION (0x7FFFFFFF & ~jsFState_LOCAL_VARIABLE_VARSLOT_FLAG)
    /* Use as the argument of Return, to indicate that there is no return statement and we need to return undefined. */
    /* jsFState_IsLocalVariableVarSlot() must be return sii_false when it called with this value. */

struct jsFExecContext_ {
    jsFExecContext_EType fContextType;
    jsFCellObject *fFunction;
    jsFValue fThis;
    jsFScopeChain fScopeChain;
    sii_int fArgBase;
    sii_int fStackBase;
    sii_int fStackBottom;
    jsFValue *fStackBaseAddress; /* Just to access varslots quickly */
    sii_int fSavedPC;
    sii_int fSavedSP;
    sii_int fNArgs;
    jsFValue *fArgumentBaseAddress; /* Just to access arguments quickly */
    sii_int fReturnValueVarSlot;
    jsFCellObject *fVariableObject;
    jsFCell *fContextGCHeap;
    jsFCell *fContextGCHeapTail;
    sii_int fContextIndex; /* Indicate where this context is placed in jsFContextStack */
    sii_int fLastFunctionLambdaContextIndex;
#ifdef SII_CONFIG_DEBUG
    sii_bool fDebugIsInVarSlotMode;
#endif
};

struct jsFContextStack_ {
    jsFExecContext *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
    jsFExecContext *fCurrentContext; /* Just to access current context quickly */
};
typedef struct jsFContextStack_ jsFContextStack;

#define jsFContextStack_CurrentContext_(self) ((self)->fCurrentContext)

#ifdef SII_CONFIG_DEBUG
jsFExecContext *jsFContextStack_CurrentContext(jsFContextStack *self);
#else
#define jsFContextStack_CurrentContext(self) jsFContextStack_CurrentContext_(self)
#endif

/* property cache */

struct jsFPropertyCache_ {
    sii_int fScopePropertyGeneration;
};
typedef struct jsFPropertyCache_ jsFPropertyCache;

#define jsFPropertyCache_INVALID_ENTRY  0

struct jsFScopeCacheEntry_ {
    jsFCellObject *fFunction;
    jsFCellObject *fObject;
    sii_int fPropIndex;
#ifdef SII_CONFIG_DEBUG
    jsFCellString *fPropName;
#endif
};
typedef struct jsFScopeCacheEntry_ jsFScopeCacheEntry;

struct jsFLayoutInfoCacheEntry_ {
    jsFLayoutInfo *fLayoutInfo;
    sii_int fPropIndex;
#ifdef SII_CONFIG_DEBUG
    jsFCellString *fPropName;
#endif
};
typedef struct jsFLayoutInfoCacheEntry_ jsFLayoutInfoCacheEntry;

#define jsFPropertyInlineCacheEntry_NITEMS  4

struct jsFPropertyInlineCacheEntry_ {
    sii_int fGeneration;
    sii_int fNItems;
    union {
        jsFScopeCacheEntry Scope;
        jsFLayoutInfoCacheEntry Items[jsFPropertyInlineCacheEntry_NITEMS];
    } u;
};

/* {{{ */
/* }}} */

/* eval cache */

#define jsFEvalCache_SOURCE_MAX_LENGTH 128
#define jsFEvalCache_MAX_ENTRY 16

struct jsFEvalCacheEntry_ {
    jsFCellLambda *fLambda;
    jsFCellString *fSource;
};
typedef struct jsFEvalCacheEntry_ jsFEvalCacheEntry;

struct jsFEvalCache_ {
    jsFEvalCacheEntry fEntry[jsFEvalCache_MAX_ENTRY];
    sii_int fNEntries;
    sii_int fOldestEntry;
};
typedef struct jsFEvalCache_ jsFEvalCache;

#ifdef SII_CONFIG_JS_USE_TRACE

/* trace */

sii_enum (jsFTrace_EEventType) {
    jsFTrace_EVENT_ENTER_FUNCTION,
    jsFTrace_EVENT_EXIT_FUNCTION,
    jsFTrace_NEVENTS
};

typedef void (*jsFTraceProc)(jsFState *in_js, jsFTrace_EEventType in_type, jsFValue in_v);


/* profiler */

struct jsFProfiler_ {
    jsFState *fState;
    FList fFunctionList;
    FList fFrameStack;
};
typedef struct jsFProfiler_ jsFProfiler;

struct jsFProfilerFunction_ {
    sii_opaque fID;
    jsFCellLambda *fFunctionLambda;
    sii_int fCount;
    sii_int fTotalTime;
    sii_int fChildTime;
    sii_int fRecursionDepth;
    /* derived values */
    sii_int fSelfTimePercent;
    sii_int fSelfTime;
    sii_int fSelfTimePerCall;
    sii_int fTotalTimePerCall;
};
typedef struct jsFProfilerFunction_ jsFProfilerFunction;

struct jsFProfilerFrame_ {
    jsFProfilerFunction *fFunction;
    sii_int fStartTime;
};
typedef struct jsFProfilerFrame_ jsFProfilerFrame;

/* {{{ */
sii_bool jsFProfiler_Initialize(jsFProfiler *self, jsFState *in_js);
void jsFProfiler_Finalize(jsFProfiler *self);
void jsFProfiler_Trace(jsFState *in_js, jsFTrace_EEventType in_type, jsFValue in_v);

/* }}} */

#endif

#ifdef SII_CONFIG_JS_USE_STATISTICS

/* statistics */

struct jsFStatisticsInstructionFusion_ {
    sii_int fLessAndJumpFalse;
    sii_int fGlobalGetLeftAndLoadIntRightAndLessAndJumpFalse;
};
typedef struct jsFStatisticsInstructionFusion_ jsFStatisticsInstructionFusion;

struct jsFStatisticsPropertyAccessFrom_ {
    sii_int fPut;
    sii_int fGet, fGetAsThis;
    sii_int fPutProp, fPutPropN;
    sii_int fGetProp, fGetPropN;
    sii_int fGetPropAsThis;
    sii_int fPutPropK;
    sii_int fPutPropKNoPop;
    sii_int fGetPropK;
    sii_int fGetPropKAsThis;
    sii_int fPreIncProp;
    sii_int fPreIncPropK;
    sii_int fPreDecProp;
    sii_int fPreDecPropK;
    sii_int fPostIncProp;
    sii_int fPostIncPropK;
    sii_int fPostDecProp;
    sii_int fPostDecPropK;
};
typedef struct jsFStatisticsPropertyAccessFrom_ jsFStatisticsPropertyAccessFrom;

struct jsFStatistics_ {
    sii_int fPropertyCacheNNotExistingMisses;
    sii_int fScopeCacheNHits;
    sii_int fScopeCacheNMisses;
    sii_int fScopeInlineCacheNUpdate;
    sii_int fLayoutInfoNHits;
    sii_int fLayoutInfoNMisses;
    sii_int fLayoutInfoInlineCacheNUpdate;
    sii_int fNLambdaExecSteps;
    sii_int fNProgressiveExecSteps;
    sii_int fNLambdaCall;
    sii_int fNNativeCall;
    sii_int fNProgressiveCall;
    jsFStatisticsPropertyAccessFrom fPropertyAccessFrom;
    jsFStatisticsInstructionFusion fInstructionFusion;
};
typedef struct jsFStatistics_ jsFStatistics;

struct jsFStatisticsGlobal_ {
    sii_int fNCell;
    sii_int fNCellNumberDouble;
    sii_int fNCellString;
    sii_int fNCellStringObject;
    sii_int fNCellFixedString;
    sii_int fNCellArrayObject;
    sii_int fNCellObjectObject;
    sii_int fNCellLambda;
    sii_int fNCellFunctionLambda;
    sii_int fNCellArgument;
    sii_int fNCellLocal;
    sii_int fNLayoutInfo;
    sii_int fLayoutInfoMaxLevel;
    sii_int fLayoutInfoMaxTransit;
};
typedef struct jsFStatisticsGlobal_ jsFStatisticsGlobal;

#endif


/* stock */

#define jsFGlobalStock_MAX_ONE_CHAR_STRING 128 /* ASCII 0x00 ~ 0x7f */
#define jsFGlobalStock_MAX_NUMBER_STRING 100 /* "0" ~ "99" */

struct jsFGlobalStock_ {
    sii_bool fInitialized;
    jsFCellObject *fToPrimitiveHintNone;
    jsFCellObject *fToPrimitiveHintNumber;
    jsFCellObject *fToPrimitiveHintString;
    jsFCellObject *fDefaultValuePrefNumber;
    jsFCellObject *fDefaultValuePrefString;
    jsFCellObject *fToString;
    jsFCellObject *fToNumber;
    jsFCellString *fIdent[SII_VCID_JSID_ENUMS];
    jsFCellString *fOneCharString[jsFGlobalStock_MAX_ONE_CHAR_STRING];
    jsFCellString *fNumberString[jsFGlobalStock_MAX_NUMBER_STRING];
    /* operators */
    jsFCellObject *fDoPutPropProgressive;
    jsFCellObject *fDoGetPropProgressive;
    jsFCellObject *fDoDelPropProgressive;
    jsFCellObject *fDoInProgressive;
    jsFCellObject *fDoEqualProgressive;
    jsFCellObject *fDoNotEqualProgressive;
    jsFCellObject *fDoAddProgressive;
    jsFCellObject *fDoSubProgressive;
    jsFCellObject *fDoMulProgressive;
    jsFCellObject *fDoDivProgressive;
    jsFCellObject *fDoModProgressive;
    jsFCellObject *fDoLShiftProgressive;
    jsFCellObject *fDoRShiftProgressive;
    jsFCellObject *fDoURShiftProgressive;
    jsFCellObject *fDoLessProgressive;
    jsFCellObject *fDoGreaterProgressive;
    jsFCellObject *fDoLessEqProgressive;
    jsFCellObject *fDoGreaterEqProgressive;
    jsFCellObject *fDoBitAndProgressive;
    jsFCellObject *fDoBitXorProgressive;
    jsFCellObject *fDoBitOrProgressive;
    jsFCellObject *fDoBitNotProgressive;
    jsFCellObject *fDoTypeofIdentProgressive;
    jsFCellObject *fDoTypeofPropProgressive;
    jsFCellObject *fDoToNumberProgressive;
    jsFCellObject *fDoChangeSignProgressive;
    jsFCellObject *fDoIncDecProgressive;
    jsFCellObject *fDoIncDecVarSlotProgressive;
    jsFCellObject *fDoIncDecGlobalProgressive;
    jsFCellObject *fDoIncDecPropProgressive;
    jsFCellObject *fDoPutPropLengthProgressive;
    jsFCellObject *fDoJumpAfterProgressiveCallProgressive;
    jsFCellObject *fDoJumpFalseAfterProgressiveCallProgressive;
};
typedef struct jsFGlobalStock_ jsFGlobalStock;

struct jsFHostStock_ {
    sii_bool fInitialized;
    jsFCellObject *fObjectFunc;
    jsFCellObject *fObjectProto;
    jsFCellObject *fFunctionFunc;
    jsFCellObject *fFunctionProto;
    jsFCellObject *fArrayFunc;
    jsFCellObject *fArrayProto;
    jsFCellObject *fDateFunc;
    jsFCellObject *fDateProto;
    jsFCellObject *fBooleanFunc;
    jsFCellObject *fBooleanProto;
    jsFCellObject *fNumberFunc;
    jsFCellObject *fNumberProto;
    jsFCellObject *fStringFunc;
    jsFCellObject *fStringProto;
    jsFCellObject *fRegExpFunc;
    jsFCellObject *fRegExpProto;
    jsFCellObject *fErrorFunc;
    jsFCellObject *fErrorProto;
    jsFCellObject *fEvalErrorFunc;
    jsFCellObject *fEvalErrorProto;
    jsFCellObject *fRangeErrorFunc;
    jsFCellObject *fRangeErrorProto;
    jsFCellObject *fRefErrorFunc;
    jsFCellObject *fRefErrorProto;
    jsFCellObject *fSyntaxErrorFunc;
    jsFCellObject *fSyntaxErrorProto;
    jsFCellObject *fTypeErrorFunc;
    jsFCellObject *fTypeErrorProto;
    jsFCellObject *fURIErrorFunc;
    jsFCellObject *fURIErrorProto;
    jsFCellObject *fEvalFunc;
    /* for DOM prototypes */
    jsFCellObject *fExtraProtoArray;
};
typedef struct jsFHostStock_ jsFHostStock;


/* fixed string tree */

#define jsFCellFixedStringTree_ROOT_SIZE 509

struct jsFCellFixedStringTree_ {
    jsFCellFixedString *fRoot[jsFCellFixedStringTree_ROOT_SIZE];
};
typedef struct jsFCellFixedStringTree_ jsFCellFixedStringTree;

/* {{{ */
/* }}} */


/* context gc free list */

struct jsFContextGCFreeList_ {
    jsFCell *fCellNumberDoubleList;
    jsFCell *fCellNormalStringList;
    jsFCell *fCellSmallStringList;
    jsFCell *fCellSharedStringList;
    jsFCell *fCellObjectPropEnumList;
    jsFCell *fCellSubStringArrayList;
};
typedef struct jsFContextGCFreeList_ jsFContextGCFreeList;


/* gc root base class */

typedef struct jsFGCRoot_ jsFGCRoot;

struct jsFGCRoot_vtbl_ {
    void (*mark_child_cells)(jsFGCRoot *self, sii_int in_generation);
};
typedef struct jsFGCRoot_vtbl_ jsFGCRoot_vtbl;

struct jsFGCRoot_ {
    SII_ROM jsFGCRoot_vtbl *v;
    jsFGCRoot *fNext;  /* root set link */
};


/* universal state */

struct jsFUniversalState_ {
    FVarBag fVarBag;
    FBag fBag;
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
    void **fVMLabelAddressTable;
#endif
};
typedef struct jsFUniversalState_ jsFUniversalState;

#define jsFUniversalState_AllocItem_(self, nbytes) FBag_NewItem(&(self)->fBag, (nbytes))
#define jsFUniversalState_FreeItem_(self, item) FBag_DeleteItem(&(self)->fBag, (item))

/* {{{ */
sii_bool jsFUniversalState_Initialize(jsFUniversalState *self);
void jsFUniversalState_Finalize(jsFUniversalState *self);
#ifdef SII_CONFIG_DEBUG
void *jsFUniversalState_AllocItem(jsFUniversalState *self, sii_int in_nbytes);
void jsFUniversalState_FreeItem(jsFUniversalState *self, void *in_item);
#else
#define jsFUniversalState_AllocItem(self, nbytes) jsFUniversalState_AllocItem_(self, nbytes)
#define jsFUniversalState_FreeItem(self, item) jsFUniversalState_FreeItem_(self, item)
#endif
/* }}} */


/* global state (corresponds to a unit of related browsing contexts [HTML5 4.1.5 Threads].) */

enum {
    jsFState_GCGEN_YOUNG = 0,
    jsFState_GCGEN_OLD,
    jsFState_GCGEN_IMMORTAL,
    jsFState_GCGEN_IMMORTAL_ISOLATED,
    jsFState_NGCGENERATIONS
};

struct jsFGlobalState_ {
    sii_int fNRefs;
    jsFUniversalState *fUniversalState;
    FVarBag fVarBag;
    FBag fBag;
    sii_int fGCSuspendedCount;
    sii_int fNAllocatedItems;
    sii_int fNAllocatedBytes;
    jsFGlobalStock fGlobalStock;
    jsFGCRoot *fGCRootSet;
    jsFCell *fGlobalHeap[jsFState_NGCGENERATIONS];
    jsFPropertyCache fPropertyCache;
    jsFCellFixedStringTree fCellFixedStringTree;
    jsFContextGCFreeList fContextGCFreeList;         /* Free list for ContextGC */
    jsFLayoutInfoBag fLayoutInfoBag; /* Type information */
    jsFEvalCache fEvalCache;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFStatisticsGlobal fStatistics;
#endif
};

#define jsFGlobalState_DeleteCell_(self, cell) jsFGlobalState_FreeItem((self), (cell))
#define jsFGlobalState_AddRef_(self) ((void)(++((self)->fNRefs)))
#define jsFGlobalState_Release_(self) (--((self)->fNRefs) == 0 ? jsFGlobalState_Delete(self, sii_nil) : (void)0)
#define jsFGlobalState_VarBag_(self) (&(self)->fVarBag)
#define jsFGlobalState_Bag_(self) (&(self)->fBag)
#define jsFGlobalState_GCSuspended_(self) ((self)->fGCSuspendedCount != 0)
#define jsFGlobalState_SuspendGC_(self) ((void)((self)->fGCSuspendedCount += 1))
#define jsFGlobalState_ResumeGC_(self) ((void)((self)->fGCSuspendedCount -= 1))

/* {{{ */
jsFGlobalState *jsFGlobalState_New(jsFUniversalState *in_us);
void jsFGlobalState_Delete(jsFGlobalState *self, jsFState *in_js);
void *jsFGlobalState_AllocItem(jsFGlobalState *self, sii_int in_nbytes);
void jsFGlobalState_FreeItem(jsFGlobalState *self, void *in_item);
void *jsFGlobalState_ReallocItem(jsFGlobalState *self, void *in_cur_item, sii_int in_cur_size, sii_int in_new_size);
void *jsFGlobalState_NewCell(jsFGlobalState *self, sii_int in_nbytes);
void jsFGlobalState_Mark(jsFGlobalState *self);
void jsFGlobalState_Sweep(jsFGlobalState *self);
void jsFGlobalState_CollectGarbage(jsFGlobalState *self);
void jsFGlobalState_AddToGCRootSet(jsFGlobalState *self, jsFGCRoot *in_gc_root);
void jsFGlobalState_RemoveFromGCRootSet(jsFGlobalState *self, jsFGCRoot *in_gc_root);
void jsFGlobalState_ChangeGenerationOfHeap(jsFGlobalState *self, sii_int in_from, sii_tiny in_to);
#ifdef SII_CONFIG_LOOM
sii_bool jsFGlobalState_ResetEvalCache(jsFGlobalState *self);
#endif
#ifdef SII_CONFIG_DEBUG
void jsFGlobalState_AddRef(jsFGlobalState *self);
void jsFGlobalState_Release(jsFGlobalState *self);
void jsFGlobalState_DeleteCell(jsFGlobalState *self, void *in_cell);
FVarBag *jsFGlobalState_VarBag(jsFGlobalState *self);
FBag *jsFGlobalState_Bag(jsFGlobalState *self);
sii_bool jsFGlobalState_GCSuspended(jsFGlobalState *self);
void jsFGlobalState_SuspendGC(jsFGlobalState *self);
void jsFGlobalState_ResumeGC(jsFGlobalState *self);
#else
#define jsFGlobalState_AddRef(self) jsFGlobalState_AddRef_(self)
#define jsFGlobalState_Release(self) jsFGlobalState_Release_(self)
#define jsFGlobalState_DeleteCell(self, cell) jsFGlobalState_DeleteCell_(self, cell)
#define jsFGlobalState_VarBag(self) jsFGlobalState_VarBag_(self)
#define jsFGlobalState_Bag(self) jsFGlobalState_Bag_(self)
#define jsFGlobalState_GCSuspended(self) jsFGlobalState_GCSuspended_(self)
#define jsFGlobalState_SuspendGC(self) jsFGlobalState_SuspendGC_(self)
#define jsFGlobalState_ResumeGC(self) jsFGlobalState_ResumeGC_(self)
#endif
/* }}} */


/* host state */

struct jsFHostState_ {
    jsFGCRoot b;
    sii_int fNRefs;
    jsFGlobalState *fGlobalState;
    jsFCellObject *fGlobalObject;
    jsFHostStock fHostStock;
    jsutil_random_state fRandomState;
};
typedef struct jsFHostState_ jsFHostState;

#define jsFHostState_GlobalState_(self) ((self)->fGlobalState)
#define jsFHostState_AddRef_(self) ((void)(++((self)->fNRefs)))
#define jsFHostState_Release_(self) (--((self)->fNRefs) == 0 ? jsFHostState_Delete(self) : (void)0)

/* {{{ */
jsFHostState *jsFHostState_New(jsFGlobalState *in_gs);
void jsFHostState_Delete(jsFHostState *self);
#ifdef SII_CONFIG_DEBUG
void jsFHostState_AddRef(jsFHostState *self);
void jsFHostState_Release(jsFHostState *self);
jsFGlobalState *jsFHostState_GlobalState(jsFHostState *self);
#else
#define jsFHostState_AddRef(self) jsFHostState_AddRef_(self)
#define jsFHostState_Release(self) jsFHostState_Release_(self)
#define jsFHostState_GlobalState(self) jsFHostState_GlobalState_(self)
#endif
/* }}} */

/* state */

#define jsFState_FLAG_POLL_CONTINUE  0x00000001
#define jsFState_FLAG_THROW_ERROR    0x00000002

sii_enum (jsFState_EStage) {
    jsFState_STAGE_DORMANT,
    jsFState_STAGE_COMPILING,
    jsFState_STAGE_EXECUTING,
    /* do not change the order; stages below are terminal conditions */
    jsFState_STAGE_EXECUTED,
    jsFState_STAGE_ABORTED,
    jsFState_STAGE_ERROR_FATAL,
    jsFState_STAGE_ERROR_EXCEPTION,
    jsFState_STAGE_ERROR_SYNTAX,
    jsFState_NSTAGES
};

struct jsFState_ {
    jsFGCRoot b;
    jsFGlobalState *fGlobalState;
    jsFHostState *fHostState;
    jsFState_EStage fStage;
    jsFContextStack fContextStack;
    jsFStack fStack;
    sii_int fPC;
    sii_int fBlockingCount;
    jsFProgram *fProgram;
    jsFCellObject *fGlobalObject;
    jsFValue fLastStatementValue;
    jsFState_EError fLastError;
    jsFLayoutInfo *fObjectLiteralLayoutInfoRoot;
    void (*fPrintProc)(sii_wchar *in_s, sii_int in_len, sii_bool in_newline);
    sii_int fFlag;
    sii_opaque fUserData;
#ifdef SII_CONFIG_JS_DEBUG
	sii_int fLastLineNumber;
	sii_int fLastPos;
	sii_pix fScriptPix;
#endif
#ifdef SII_CONFIG_JS_USE_TRACE
    jsFTraceProc fTraceProc;
    jsFProfiler fProfiler;
#endif
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFStatistics fStatistics;
#endif
};

#define jsFState_LOCAL_VARIABLE_VARSLOT_FLAG (sii_numeric_cast(sii_word, 1) << 30)

#define jsFState_HostState_(self) ((self)->fHostState)
#define jsFState_GlobalState_(self) ((self)->fGlobalState)
#define jsFState_HostStock_(self) (&jsFState_HostState((self))->fHostStock)
#define jsFState_GlobalStock_(self) (&jsFState_GlobalState((self))->fGlobalStock)
#define jsFState_UniversalState_(self) (jsFState_GlobalState((self))->fUniversalState)
#define jsFState_AllocUniversalItem_(self, nbytes) jsFUniversalState_AllocItem(jsFState_UniversalState((self)), (nbytes))
#define jsFState_FreeUniversalItem_(self, item) jsFUniversalState_FreeItem(jsFState_UniversalState((self)), (item))
#define jsFState_AllocGlobalItem_(self, nbytes) jsFGlobalState_AllocItem(jsFState_GlobalState((self)), (nbytes))
#define jsFState_FreeGlobalItem_(self, item) jsFGlobalState_FreeItem(jsFState_GlobalState((self)), (item))
#define jsFState_ReallocGlobalItem_(self, cur_item, cur_size, new_size) jsFGlobalState_ReallocItem(jsFState_GlobalState((self)), (cur_item), (cur_size), (new_size))
#define jsFState_DeleteCell_(self, cell) jsFGlobalState_DeleteCell(jsFState_GlobalState((self)), (cell))
#define jsFState_PushValue_(self, v) jsFStack_PushValue(&(self)->fStack, v, self)
#define jsFState_PushUndefined_(self) jsFStack_PushUndefined(&(self)->fStack, self)
#define jsFState_PushNull_(self) jsFStack_PushNull(&(self)->fStack, self)
#define jsFState_PushVoid_(self) jsFStack_PushVoid(&(self)->fStack, self)
#define jsFState_PushNumberNaN_(self) jsFStack_PushNumberNaN(&(self)->fStack, self)
#define jsFState_PushNumberNegativeZero_(self) jsFStack_PushNumberNegativeZero(&(self)->fStack, self)
#define jsFState_PushNumberInteger_(self, n) jsFStack_PushNumberInteger(&(self)->fStack, n, self)
#define jsFState_PushObject_(self, o) jsFStack_PushObject(&(self)->fStack, o, self)
#define jsFState_PushString_(self, s) jsFStack_PushString(&(self)->fStack, s, self)
#define jsFState_PushBoolean_(self, b) jsFStack_PushBoolean(&(self)->fStack, b, self)
#define jsFState_PushOpaque_(self, o) jsFStack_PushOpaque(&(self)->fStack, o, self)
#define jsFState_StackGetAt_(self, n) jsFStack_GetAtNeg(&(self)->fStack, n)
#define jsFState_StackSetAt_(self, n, v) jsFStack_SetAtNeg(&(self)->fStack, n, v)
#define jsFState_GetArgument_(self, n) (jsFState_CurrentContext(self)->fArgumentBaseAddress[(n)])
#define jsFState_SetArgument_(self, n, v) ((void)(jsFState_CurrentContext(self)->fArgumentBaseAddress[(n)] = (v)))
#define jsFState_GetContextArgument_(self, ctx, n) (((ctx)->fArgumentBaseAddress)[(n)])
#define jsFState_GetContextVarSlot_(self, ctx, n) (((ctx)->fStackBaseAddress)[(n)])
#define jsFState_SetContextVarSlot_(self, ctx, n, v) ((void)(((ctx)->fStackBaseAddress)[(n)] = (v)))
#define jsFState_PThis_(self) (&jsFState_CurrentContext(self)->fThis)
#define jsFState_GetThis_(self) (jsFState_CurrentContext(self)->fThis)
#define jsFState_StackPop_(self) jsFStack_Pop(&(self)->fStack)
#define jsFState_StackDrop_(self) jsFStack_Drop(&(self)->fStack)
#define jsFState_IsStackEmpty_(self) (jsFState_CurrentContext(self)->fStackBottom == (self)->fStack.fCurrentLength)
#define jsFState_CurrentContext_(self) jsFContextStack_CurrentContext(&(self)->fContextStack)
#define jsFState_CallingContext_(self) jsFContextStack_CallingContext(&(self)->fContextStack)
#define jsFState_EvalCallingContext_(self) jsFContextStack_EvalCallingContext(&(self)->fContextStack)
#define jsFState_GetContextByContextIndex_(self, n) jsFContextStack_GetByContextIndex(&(self)->fContextStack, n)
#define jsFState_IsInSysLevel_(self) jsFContextStack_IsInSysLevel(&(self)->fContextStack)
#define jsFState_SetLastStatementValue_(self, v) ((void)((self)->fLastStatementValue = (v)))
#define jsFState_SetLastError_(self, err) ((void)((self)->fLastError = (err)))
#define jsFState_LastError_(self) ((self)->fLastError)
#define jsFState_Program_(self) ((self)->fProgram)
#define jsFState_StockIdent_(self, n) (jsFState_GlobalStock(self)->fIdent[(n)])
#define jsFState_StockIdentValue_(self, n) (jsFValue_ValueOfString(jsFState_GlobalStock(self)->fIdent[(n)]))
#define jsFState_StockOneCharString_(self, n) (jsFState_GlobalStock(self)->fOneCharString[(n)])
#define jsFState_StockNumberString_(self, n) (jsFState_GlobalStock(self)->fNumberString[(n)])
#define jsFState_NewOrUseStockFixedCellStringUN_(self, i) ((sii_numeric_cast(sii_int, (i)) < jsFGlobalStock_MAX_NUMBER_STRING)? jsFState_StockNumberString((self), sii_numeric_cast(sii_int, (i))): jsFState_NewCellFixedStringUN((self), sii_numeric_cast(sii_word, (i))))
#define jsFState_New_(us) jsFState_NewDefaultState(us, sii_nil)
#define jsFState_StoreExecStateAfterCall_(self, in_nitems_for_call) { jsFExecContext *ctx; ctx = jsFState_CurrentContext((self)); ctx->fSavedPC = (self)->fPC; ctx->fSavedSP = jsFStack_SP(&(self)->fStack) - (in_nitems_for_call); }
#define jsFState_RestoreExecState_(self) { jsFExecContext *ctx; ctx = jsFState_CurrentContext(self); (self)->fPC = ctx->fSavedPC; jsFStack_SetSP(&(self)->fStack, ctx->fSavedSP); }
#define jsFState_IsLocalVariableVarSlot_(s) ((sii_numeric_cast(sii_word, (s)) & jsFState_LOCAL_VARIABLE_VARSLOT_FLAG) != 0)
#define jsFState_SetLocalVariableVarSlotFlag_(lid) (sii_numeric_cast(sii_int, (sii_numeric_cast(sii_word, (lid)) | jsFState_LOCAL_VARIABLE_VARSLOT_FLAG)))
#define jsFState_ClearLocalVariableVarSlotFlag_(s) (sii_numeric_cast(sii_int, (sii_numeric_cast(sii_word, (s)) & ~jsFState_LOCAL_VARIABLE_VARSLOT_FLAG)))
#define jsFState_ResetEscapeCondition_(self) ((void)((self)->fBlockingCount = 0))
#define jsFState_CheckEscapeCondition_(self) ((self)->fBlockingCount++ >= SII_JS_MAXPROGRESS)
#define jsFState_LayoutInfoBag_(self) (&jsFState_GlobalState(self)->fLayoutInfoBag)
#define jsFState_GlobalVarBag_(self) jsFGlobalState_VarBag(jsFState_GlobalState(self))
#define jsFState_GlobalBag_(self) jsFGlobalState_Bag(jsFState_GlobalState(self))
#define jsFState_GCSuspended_(self) jsFGlobalState_GCSuspended(jsFState_GlobalState(self))
#define jsFState_SuspendGC_(self) jsFGlobalState_SuspendGC(jsFState_GlobalState(self))
#define jsFState_ResumeGC_(self) jsFGlobalState_ResumeGC(jsFState_GlobalState(self))
#ifdef SII_CONFIG_JS_USE_TRACE
#define jsFState_SetTraceProc_(self, proc) ((void)((self)->fTraceProc = (proc)))
#else
#define jsFState_SetTraceProc_(self, proc) ((void)0)
#endif
#define jsFState_GetVarSlot_(self, n) (jsFState_CurrentContext(self)->fStackBaseAddress[(n)])
#define jsFState_SetVarSlot_(self, n, v) ((void)(jsFState_CurrentContext(self)->fStackBaseAddress[(n)] = (v)))

/* {{{ */
jsFState *jsFState_NewDefaultState(jsFUniversalState *in_us, jsFState *in_opener);
jsFState *jsFState_NewMoreState(jsFState *self);
void jsFState_Delete(jsFState *self);
sii_bool jsFState_PrepareStandardObjects(jsFState *self);
void *jsFState_NewCell(jsFState *self, sii_int in_nbytes);
#ifdef SII_CONFIG_JS_USE_CONTEXTGC
void jsFState_ChainCellToGlobalHeap(jsFState *self, jsFCell *in_cell);
void *jsFState_NewContextGCAwareCell_(jsFState *self, sii_int in_nbytes);
#define jsFState_NewContextGCAwareCell(self, in_nbytes) jsFState_NewContextGCAwareCell_(self, in_nbytes)
void jsFState_CleanupContextGCHeaps(jsFState *self);
#endif
sii_int jsFState_VMExec(jsFState *self);
sii_bool jsFState_VMExecNewRegExp(jsFState *self);
jsFCellLambda *jsFState_NewCellLambda(jsFState *self, jsFExecContext_EType in_ctx_type);
void jsFState_CollectGarbage(jsFState *self);
void jsFCell_Mark(jsFCell *in_cell, sii_int in_generation);
sii_bool jsFState_PrepareInternalFunctions(jsFState *self, jsFGlobalStock *in_stock);
sii_bool jsFState_PrepareOperatorFunctions(jsFState *self, jsFGlobalStock *in_stock);
sii_bool jsFState_PreparePrintGlobalFunction(jsFState *self, void (*in_print_proc)(sii_wchar *, sii_int, sii_bool));
sii_bool jsFState_PrepareGCGlobalFunction(jsFState *self);
jsFCellLambda *jsFState_GenerateCode(jsFState *self, jsFCellString *in_source, sii_bool in_as_function);
void jsFState_ProfilerStart(jsFState *self);
void jsFState_ProfilerPrintResult(jsFState *self);
void jsFState_SwitchToStackModeForException(jsFState *self);
jsFState_EError jsFState_Execute(jsFState *self);
void jsFState_Abort(jsFState *self);
void jsFState_AttachProgram(jsFState *self, jsFProgram *in_program);
void jsFState_AttachProgramAfterCustomCall(jsFState *self, jsFProgram *in_program);
jsFProgram *jsFState_DetachProgram(jsFState *self);
jsFValue jsFState_ResultOfExecution(jsFState *self);
jsFCellObject *jsFState_NewFuncLambda(jsFState *self, jsFExecContext *in_ctx, jsFValue in_lambda);
jsFValue jsFState_IncNumber(jsFState *self, jsFValue in_v);
jsFValue jsFState_DecNumber(jsFState *self, jsFValue in_v);
jsFValue jsFState_DelPropPrimitive(jsFState *self, jsFValue in_obj, jsFValue in_propname);
jsFValue jsFState_Typeof(jsFState *self, jsFValue in_v);
jsFValue jsFState_ChangeSignNumber(jsFState *self, jsFValue in_v);
jsFValue jsFState_BitNotNumber(jsFState *self, jsFValue in_v);
jsFValue jsFState_MulNumber(jsFState *self, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_DivNumber(jsFState *self, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_ModNumber(jsFState *self, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_AddNumber(jsFState *self, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_AddPrimitive(jsFState *self, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_SubNumber(jsFState *self, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_LShiftNumber(jsFState *in_js, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_RShiftNumber(jsFState *in_js, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_URShiftNumber(jsFState *in_js, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_BitAndNumber(jsFState *self, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_BitXorNumber(jsFState *self, jsFValue in_left, jsFValue in_right);
jsFValue jsFState_BitOrNumber(jsFState *self, jsFValue in_left, jsFValue in_right);
sii_bool jsFState_MakeContextReferable(jsFState *self, jsFExecContext *in_ctx);
sii_bool jsFState_DoCallGetterProgressive(jsFState *self, sii_int in_dest_varslot, jsFCellObject *in_func, jsFValue in_obj);
void jsFState_UpdateScopeInlineCache(jsFPropertyInlineCacheEntry *in_ice, sii_int in_gen, jsFCellObject *in_obj, sii_int in_index, jsFCellObject *in_func);
sii_bool jsFState_DoCallSetterProgressive(jsFState *self, jsFCellObject *in_func, jsFValue in_obj, jsFValue in_value);
void jsFState_UpdateLayoutInfoInlineCache(jsFPropertyInlineCacheEntry *in_ice, sii_int in_gen, jsFCellObject *in_obj, sii_int in_index);
sii_bool jsFState_DoCallPutPropProgressive(jsFState *self, jsFValue in_obj, jsFValue in_propname, jsFValue in_value);
sii_bool jsFState_DoCallGetPropProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_obj, jsFValue in_propname);
sii_bool jsFState_DoCallIncDecProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_name, jsFValue in_this, sii_bool in_post, sii_bool in_dec);
sii_bool jsFState_DoCallIncDecVarSlotProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_value, sii_int in_varslot, sii_bool in_post, sii_bool in_dec);
sii_bool jsFState_DoCallIncDecGlobalProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_value, sii_int in_lid, sii_bool in_post, sii_bool in_dec);
sii_bool jsFState_DoCallIncDecPropProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_obj, jsFValue v_name, sii_bool in_post, sii_bool in_dec);
void jsFState_PrepareCallByStack(jsFState *self, sii_int in_return_value_varslot);
sii_bool jsFState_DoCallTypeofIdentProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_name);
sii_bool jsFState_DoCallTypeofPropProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_obj, jsFValue v_name);
sii_bool jsFState_EqualPrimitive(jsFState *self, jsFValue in_left, jsFValue in_right, sii_bool *out_eq);
jsFExecContext *jsFState_EnterContext(jsFState *self, jsFExecContext_EType in_type, jsFCellObject *in_func, sii_int in_arg_base, sii_int in_nargs);
void jsFState_ExitContext(jsFState *self);
void jsFState_UpdateStackBaseAddress(jsFState *self);
#ifdef SII_CONFIG_DEBUG
jsFHostState *jsFState_HostState(jsFState *self);
jsFGlobalState *jsFState_GlobalState(jsFState *self);
jsFHostStock *jsFState_HostStock(jsFState *self);
jsFGlobalStock *jsFState_GlobalStock(jsFState *self);
jsFUniversalState *jsFState_UniversalState(jsFState *self);
void *jsFState_AllocUniversalItem(jsFState *self, sii_int in_nbytes);
void jsFState_FreeUniversalItem(jsFState *self, void *in_item);
void *jsFState_AllocGlobalItem(jsFState *self, sii_int in_nbytes);
void jsFState_FreeGlobalItem(jsFState *self, void *in_item);
void *jsFState_ReallocGlobalItem(jsFState *self, void *in_cur_item, sii_int in_cur_size, sii_int in_new_size);
void jsFState_DeleteCell(jsFState *self, void *in_cell);
void jsFState_PushValue(jsFState *self, jsFValue in_v);
void jsFState_PushUndefined(jsFState *self);
void jsFState_PushNull(jsFState *self);
void jsFState_PushVoid(jsFState *self);
void jsFState_PushNumberNaN(jsFState *self);
void jsFState_PushNumberNegativeZero(jsFState *self);
void jsFState_PushNumberInteger(jsFState *self, sii_int in_n);
void jsFState_PushObject(jsFState *self, jsFCellObject *in_o);
void jsFState_PushString(jsFState *self, jsFCellString *in_s);
void jsFState_PushBoolean(jsFState *self, sii_bool in_b);
void jsFState_PushOpaque(jsFState *self, sii_opaque in_o);
jsFValue jsFState_StackGetAt(jsFState *self, sii_int in_index);
void jsFState_StackSetAt(jsFState *self, sii_int in_index, jsFValue in_v);
jsFValue jsFState_GetArgument(jsFState *self, sii_int in_index);
void jsFState_SetArgument(jsFState *self, sii_int in_index, jsFValue v);
jsFValue jsFState_GetContextArgument(jsFState *self, jsFExecContext *in_ctx, sii_int in_index);
jsFValue jsFState_GetContextVarSlot(jsFState *self, jsFExecContext *ctx, sii_int n);
void jsFState_SetContextVarSlot(jsFState *self, jsFExecContext *ctx, sii_int n, jsFValue v);
jsFValue *jsFState_PThis(jsFState *self);
jsFValue jsFState_GetThis(jsFState *self);
jsFValue jsFState_StackPop(jsFState *self);
void jsFState_StackDrop(jsFState *self);
sii_bool jsFState_IsStackEmpty(jsFState *self);
jsFExecContext *jsFState_CurrentContext(jsFState *self);
jsFExecContext *jsFState_CallingContext(jsFState *self);
jsFExecContext *jsFState_EvalCallingContext(jsFState *self);
jsFExecContext *jsFState_GetContextByContextIndex(jsFState *self, sii_int in_index);
sii_bool jsFState_IsInSysLevel(jsFState *self);
void jsFState_SetLastStatementValue(jsFState *self, jsFValue in_v);
void jsFState_SetLastError(jsFState *self, jsFState_EError in_err);
jsFState_EError jsFState_LastError(jsFState *self);
jsFProgram *jsFState_Program(jsFState *self);
jsFCellString *jsFState_StockIdent(jsFState *self, sii_int in_n);
jsFValue jsFState_StockIdentValue(jsFState *self, sii_int in_n);
jsFCellString *jsFState_StockOneCharString(jsFState *self, sii_int in_n);
jsFCellString *jsFState_StockNumberString(jsFState *self, sii_int in_n);
jsFCellString *jsFState_NewOrUseStockFixedCellStringUN(jsFState *self, sii_word i);
jsFState *jsFState_New(jsFUniversalState *in_us);
void jsFState_StoreExecStateAfterCall(jsFState *self, sii_int in_nitems_for_call);
void jsFState_RestoreExecState(jsFState *self);
sii_int jsFState_SetLocalVariableVarSlotFlag(sii_int lid);
sii_bool jsFState_IsLocalVariableVarSlot(sii_int s);
sii_int jsFState_ClearLocalVariableVarSlotFlag(sii_int s);
void jsFState_ResetEscapeCondition(jsFState *self);
sii_bool jsFState_CheckEscapeCondition(jsFState *self);
jsFLayoutInfoBag *jsFState_LayoutInfoBag(jsFState *self);
FVarBag *jsFState_GlobalVarBag(jsFState *self);
FBag *jsFState_GlobalBag(jsFState *self);
sii_bool jsFState_GCSuspended(jsFState *self);
void jsFState_SuspendGC(jsFState *self);
void jsFState_ResumeGC(jsFState *self);
#ifdef SII_CONFIG_JS_USE_TRACE
void jsFState_SetTraceProc(jsFState *self, jsFTraceProc in_proc);
#endif
jsFValue jsFState_GetVarSlot(jsFState *self, sii_int in_index);
void jsFState_SetVarSlot(jsFState *self, sii_int in_index, jsFValue in_v);
#else
#define jsFState_HostState(self) jsFState_HostState_(self)
#define jsFState_GlobalState(self) jsFState_GlobalState_(self)
#define jsFState_HostStock(self) jsFState_HostStock_(self)
#define jsFState_GlobalStock(self) jsFState_GlobalStock_(self)
#define jsFState_UniversalState(self) jsFState_UniversalState_(self)
#define jsFState_AllocUniversalItem(self, nbytes) jsFState_AllocUniversalItem_(self, nbytes)
#define jsFState_FreeUniversalItem(self, item) jsFState_FreeUniversalItem_(self, item)
#define jsFState_AllocGlobalItem(self, nbytes) jsFState_AllocGlobalItem_(self, nbytes)
#define jsFState_FreeGlobalItem(self, item) jsFState_FreeGlobalItem_(self, item)
#define jsFState_ReallocGlobalItem(self, cur_item, cur_size, new_size) jsFState_ReallocGlobalItem_(self, cur_item, cur_size, new_size)
#define jsFState_DeleteCell(self, cell) jsFState_DeleteCell_(self, cell)
#define jsFState_PushValue(self, v) jsFState_PushValue_(self, v)
#define jsFState_PushUndefined(self) jsFState_PushUndefined_(self)
#define jsFState_PushNull(self) jsFState_PushNull_(self)
#define jsFState_PushVoid(self) jsFState_PushVoid_(self)
#define jsFState_PushNumberNaN(self) jsFState_PushNumberNaN_(self)
#define jsFState_PushNumberNegativeZero(self) jsFState_PushNumberNegativeZero_(self)
#define jsFState_PushNumberInteger(self, n) jsFState_PushNumberInteger_(self, n)
#define jsFState_PushObject(self, o) jsFState_PushObject_(self, o)
#define jsFState_PushString(self, s) jsFState_PushString_(self, s)
#define jsFState_PushBoolean(self, b) jsFState_PushBoolean_(self, b)
#define jsFState_PushOpaque(self, o) jsFState_PushOpaque_(self, o)
#define jsFState_StackGetAt(self, index) jsFState_StackGetAt_(self, index)
#define jsFState_StackSetAt(self, index, v) jsFState_StackSetAt_(self, index, v)
#define jsFState_GetArgument(self, index) jsFState_GetArgument_(self, index)
#define jsFState_SetArgument(self, index, v) jsFState_SetArgument_(self, index, v)
#define jsFState_GetContextArgument(self, ctx, index) jsFState_GetContextArgument_(self, ctx, index)
#define jsFState_GetContextVarSlot(self, ctx, n) jsFState_GetContextVarSlot_(self, ctx, n)
#define jsFState_SetContextVarSlot(self, ctx, n, v) jsFState_SetContextVarSlot_(self, ctx, n, v)
#define jsFState_PThis(self) jsFState_PThis_(self)
#define jsFState_GetThis(self) jsFState_GetThis_(self)
#define jsFState_StackPop(self) jsFState_StackPop_(self)
#define jsFState_StackDrop(self) jsFState_StackDrop_(self)
#define jsFState_IsStackEmpty(self) jsFState_IsStackEmpty_(self)
#define jsFState_CurrentContext(self) jsFState_CurrentContext_(self)
#define jsFState_CallingContext(self) jsFState_CallingContext_(self)
#define jsFState_EvalCallingContext(self) jsFState_EvalCallingContext_(self)
#define jsFState_GetContextByContextIndex(self, index) jsFState_GetContextByContextIndex_(self, index)
#define jsFState_IsInSysLevel(self) jsFState_IsInSysLevel_(self)
#define jsFState_SetLastStatementValue(self, v) jsFState_SetLastStatementValue_(self, v)
#define jsFState_SetLastError(self, err) jsFState_SetLastError_(self, err)
#define jsFState_LastError(self) jsFState_LastError_(self)
#define jsFState_Program(self) jsFState_Program_(self)
#define jsFState_StockIdent(self, n) jsFState_StockIdent_(self, n)
#define jsFState_StockIdentValue(self, n) jsFState_StockIdentValue_(self, n)
#define jsFState_StockOneCharString(self, n) jsFState_StockOneCharString_(self, n)
#define jsFState_StockNumberString(self, n) jsFState_StockNumberString_(self, n)
#define jsFState_NewOrUseStockFixedCellStringUN(self, i) jsFState_NewOrUseStockFixedCellStringUN_(self, i)
#define jsFState_New(us) jsFState_New_(us)
#define jsFState_StoreExecStateAfterCall(self, in_nitems_for_call) jsFState_StoreExecStateAfterCall_(self, in_nitems_for_call)
#define jsFState_RestoreExecState(self) jsFState_RestoreExecState_(self)
#define jsFState_SetLocalVariableVarSlotFlag(lid) jsFState_SetLocalVariableVarSlotFlag_(lid)
#define jsFState_IsLocalVariableVarSlot(s) jsFState_IsLocalVariableVarSlot_(s)
#define jsFState_ClearLocalVariableVarSlotFlag(s) jsFState_ClearLocalVariableVarSlotFlag_(s)
#define jsFState_ResetEscapeCondition(self) jsFState_ResetEscapeCondition_(self)
#define jsFState_CheckEscapeCondition(self) jsFState_CheckEscapeCondition_(self)
#define jsFState_LayoutInfoBag(self) jsFState_LayoutInfoBag_(self)
#define jsFState_GlobalVarBag(self) jsFState_GlobalVarBag_(self)
#define jsFState_GlobalBag(self) jsFState_GlobalBag_(self)
#define jsFState_GCSuspended(self) jsFState_GCSuspended_(self)
#define jsFState_SuspendGC(self) jsFState_SuspendGC_(self)
#define jsFState_ResumeGC(self) jsFState_ResumeGC_(self)
#ifdef SII_CONFIG_JS_USE_TRACE
#define jsFState_SetTraceProc(self, proc) jsFState_SetTraceProc_(self, proc)
#endif
#define jsFState_GetVarSlot(self, n) jsFState_GetVarSlot_(self, n)
#define jsFState_SetVarSlot(self, n, v) jsFState_SetVarSlot_(self, n, v)
#endif
#ifdef SII_CONFIG_DEBUG
#define jsFState_DebugDumpStack(self) jsFStack_DebugDump(&(self)->fStack)
void jsFState_DebugDumpGCInfo(jsFState *self);
#else
#define jsFState_DebugDumpStack(self) ((void)0)
#define jsFState_DebugDumpGCInfo(self) ((void)0)
#endif

/* }}} */

#define jsFState_DoJumpRel_(self, rel) ((self)->fPC += (rel) - 1, sii_true)
#define jsFState_DoCall_(self, nargs) jsFState_DoCallX(self, 0, nargs)
#define jsFState_EqualObject_(self, left, right) sii_reint_cast(sii_int, jsFCellObject_GetEqValue((left), (self))) == sii_reint_cast(sii_int, jsFCellObject_GetEqValue((right), (self)));

/* {{{ */
typedef sii_bool (*jsFOperationProc)(jsFState *self, sii_int in_operand);
sii_bool jsFState_DoCallX(jsFState *self, sii_int in_arg_base, sii_int in_nargs);
sii_bool jsFState_DoReturn(jsFState *self, jsFValue in_retval);
sii_bool jsFState_DoThrow(jsFState *self);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFState_DoJumpRel(jsFState *self, sii_int in_rel);
sii_bool jsFState_DoCall(jsFState *self, sii_int in_nargs);
sii_bool jsFState_EqualObject(jsFState *self, jsFCellObject *in_left, jsFCellObject *in_right);
#else
#define jsFState_DoJumpRel(self, rel) jsFState_DoJumpRel_(self, rel)
#define jsFState_DoCall(self, nargs) jsFState_DoCall_(self, nargs)
#define jsFState_EqualObject(self, left, right) jsFState_EqualObject_(self, left, right)
#endif
/* }}} */

sii_bool jsFState_StrictEqualValue(jsFState *self, jsFValue in_left, jsFValue in_right);

#ifdef SII_CONFIG_JS_USE_TRACE_LOG
void jsFState_FunctionTraceStart(jsFState *self);
#endif

#ifdef SII_CONFIG_JS_TEMP_GC_DEBUG
extern sii_int js_g_n_marked_cells;
extern sii_int js_g_gc_count;
#endif


#ifdef STB_PATCHES_230
/** Read 8 bytes into the double variable D from the address of the given variable V */
#define SII_PEEK_DOUBLE(D, V) {\
    	SII_CCCONFIG_POKE_32_NE(&(D), SII_CCCONFIG_PEEK_32_NE(&(V)));\
    	SII_CCCONFIG_POKE_32_NE((((sii_byte*)&(D))+4), SII_CCCONFIG_PEEK_32_NE(((sii_byte*)&(V))+4));\
}

/** Write at the address of the given variable V, the content of the double variable D (8 bytes) */
#define SII_POKE_DOUBLE(V, D) { \
	sii_double _DD = D; \
	SII_CCCONFIG_POKE_32_NE(&(V), SII_CCCONFIG_PEEK_32_NE(&_DD)); \
	SII_CCCONFIG_POKE_32_NE((((sii_byte*)&(V))+4), SII_CCCONFIG_PEEK_32_NE(((sii_byte*)&_DD)+4)); \
}
#endif /* STB_PATCHES_230 */

SII_END_C_LINKAGE

#endif
