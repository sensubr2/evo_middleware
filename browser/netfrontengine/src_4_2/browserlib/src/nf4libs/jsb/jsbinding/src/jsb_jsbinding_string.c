/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <jsb/jsbinding.h>
#include <sii/js.h>

/* NOTE:
   jsbFString is alias of jsFCellString
   jsbFBindString is a wrapper of jsFCellString with reference count
*/

/* jsbFString */

jsbFString *
jsbFBindContext_NewStringSS(jsbFBindContext *self, sii_wchar *in_s, sii_int in_len)
{
    return jsFState_NewCellFixedStringSS(self->fDefaultState, in_s, in_len);
}

jsbFString *
jsbFBindContext_NewStringCS(jsbFBindContext *self, sii_wchar *in_s)
{
    return jsbFBindContext_NewStringSS(self, in_s, sii_uc_strlen(in_s));
}

jsbFString *
jsbFBindContext_NewStringSSA(jsbFBindContext *self, sii_char *in_s, sii_int in_len)
{
    return jsFState_NewCellFixedStringSSA(self->fDefaultState, in_s, in_len);
}

jsbFString *
jsbFBindContext_NewStringCSA(jsbFBindContext *self, sii_char *in_s)
{
    return jsFState_NewCellFixedStringSSA(self->fDefaultState, in_s, sii_ac_strlen(in_s));
}

jsbFString *
jsbFBindContext_NewStringFS(jsbFBindContext *self, FString *in_s)
{
    return jsFState_NewCellFixedStringFS(self->fDefaultState, in_s);
}

jsbFString *
jsbFBindContext_NewStringN(jsbFBindContext *self, sii_int in_n)
{
    return jsFState_NewCellFixedStringN(self->fDefaultState, in_n);
}

jsbFString *
jsbFBindContext_NewStringUN(jsbFBindContext *self, sii_word in_un)
{
    return jsFState_NewCellFixedStringUN(self->fDefaultState, in_un);
}

jsbFString *
jsbFBindContext_NewString(jsbFBindContext *self, sii_int in_capacity)
{
    return jsFState_NewCellString(self->fDefaultState, in_capacity);
}

void
jsbFString_TrimToLength(jsbFString *self, jsbFBindContext *in_ctx)
{
    jsFCellString_TrimToLength(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState);
}

sii_int
jsbFString_Length(jsbFString *self)
{
    return jsFCellString_Length(sii_reint_cast(jsFCellString *, self));
}

sii_wchar *
jsbFString_GetBuffer(jsbFString *self)
{
    return jsFCellString_GetBuffer(sii_reint_cast(jsFCellString *, self));
}

sii_bool
jsbFString_AppendChar(jsbFString *self, jsbFBindContext *in_ctx, sii_int in_c)
{
    return jsFCellString_AppendChar(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_c);
}

sii_bool
jsbFString_AppendSS(jsbFString *self, jsbFBindContext *in_ctx, sii_wchar *in_s, sii_int in_len)
{
    return jsFCellString_AppendSS(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_s, in_len);
}

sii_bool
jsbFString_AppendSSA(jsbFString *self, jsbFBindContext *in_ctx, sii_char *in_s, sii_int in_len)
{
    return jsFCellString_AppendSSA(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_s, in_len);
}

sii_bool
jsbFString_AppendCS(jsbFString *self, jsbFBindContext *in_ctx, sii_wchar *in_s)
{
    return jsFCellString_AppendCS(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_s);
}

sii_bool
jsbFString_AppendCSA(jsbFString *self, jsbFBindContext *in_ctx, sii_char *in_s)
{
    return jsFCellString_AppendCSA(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_s);
}

sii_bool
jsbFString_AppendN(jsbFString *self, jsbFBindContext *in_ctx, sii_int in_n)
{
    return jsFCellString_AppendN(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_n);
}

sii_bool
jsbFString_AppendUN(jsbFString *self, jsbFBindContext *in_ctx, sii_word in_un)
{
    return jsFCellString_AppendUN(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_un);
}

sii_bool
jsbFString_AppendFBS(jsbFString *self, jsbFBindContext *in_ctx, jsbFString *in_s)
{
    return jsFCellString_AppendSS(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, jsbFString_GetBuffer(in_s), jsbFString_Length(in_s));
}

sii_bool
jsbFString_EqualSS(jsbFString *self, sii_wchar *in_s, sii_int in_len)
{
    return jsFCellString_EqualSS(sii_reint_cast(jsFCellString *, self), in_s, in_len);
}

sii_bool
jsbFString_IEqualSS(jsbFString *self, sii_wchar *in_s, sii_int in_len)
{
    return sii_uc_ss_istreq_ss(jsbFString_GetBuffer(self), jsbFString_Length(self), in_s, in_len);
}

sii_bool
jsbFString_EqualFBS(jsbFString *self, jsbFString *in_s)
{
    return jsFCellString_EqualFCS(sii_reint_cast(jsFCellString *, self), sii_reint_cast(jsFCellString *, in_s));
}

sii_bool
jsbFString_IEqualFBS(jsbFString *self, jsbFString *in_s)
{
    return sii_uc_ss_istreq_ss(jsbFString_GetBuffer(self), jsbFString_Length(self), jsbFString_GetBuffer(in_s), jsbFString_Length(in_s));
}

/* jsbFBindString */

jsbFBindString *
jsbFBindContext_NewBindStringCellString(jsbFBindContext *self, jsFCellString *in_cellstring)
{
    jsbFBindAny *ba;

    ba = jsbFBindContext_NewBindAnyValue(self, jsFValue_ValueOfString(in_cellstring));
    if (!ba)
        return sii_nil;
    return sii_reint_cast(jsbFBindString *, ba);
}

jsbFBindString *
jsbFBindContext_NewBindStringSS(jsbFBindContext *self, sii_wchar *in_s, sii_int in_len)
{
    jsFCellString *cs;

    cs = jsFState_NewCellFixedStringSS(self->fDefaultState, in_s, in_len);
    if (!cs)
        return sii_nil;
#ifndef STB_PATCHES_ST20
  return cs/*jsbFBindContext_NewBindStringCellString(self, cs)*/;
#else
  return (jsbFBindString *) cs; /*jsbFBindContext_NewBindStringCellString(self, cs)*/;
#endif
}

jsbFBindString *
jsbFBindContext_NewBindStringCS(jsbFBindContext *self, sii_wchar *in_s)
{
    return jsbFBindContext_NewBindStringSS(self, in_s, sii_uc_strlen(in_s));
}

jsbFBindString *
jsbFBindContext_NewBindStringSSA(jsbFBindContext *self, sii_char *in_s, sii_int in_len)
{
    jsFCellString *cs;

    cs = jsFState_NewCellFixedStringSSA(self->fDefaultState, in_s, in_len);
    if (!cs)
        return sii_nil;
    return jsbFBindContext_NewBindStringCellString(self, cs);
}

jsbFBindString *
jsbFBindContext_NewBindStringCSA(jsbFBindContext *self, sii_char *in_s)
{
    jsFCellString *cs;

    cs = jsFState_NewCellFixedStringSSA(self->fDefaultState, in_s, sii_ac_strlen(in_s));
    if (!cs)
        return sii_nil;
    return jsbFBindContext_NewBindStringCellString(self, cs);
}

jsbFBindString *
jsbFBindContext_NewBindStringFS(jsbFBindContext *self, FString *in_s)
{
    jsFCellString *cs;

    cs = jsFState_NewCellFixedStringFS(self->fDefaultState, in_s);
    if (!cs)
        return sii_nil;
    return jsbFBindContext_NewBindStringCellString(self, cs);
}

jsbFBindString *
jsbFBindContext_NewBindStringN(jsbFBindContext *self, sii_int in_n)
{
    jsFCellString *cs;

    cs = jsFState_NewCellFixedStringN(self->fDefaultState, in_n);
    if (!cs)
        return sii_nil;
    return jsbFBindContext_NewBindStringCellString(self, cs);
}

jsbFBindString *
jsbFBindContext_NewBindStringUN(jsbFBindContext *self, sii_word in_un)
{
    jsFCellString *cs;

    cs = jsFState_NewCellFixedStringUN(self->fDefaultState, in_un);
    if (!cs)
        return sii_nil;
    return jsbFBindContext_NewBindStringCellString(self, cs);
}

jsbFBindString *
jsbFBindContext_NewBindString(jsbFBindContext *self, sii_int in_capacity)
{
    jsFCellString *cs;

    cs = jsFState_NewCellString(self->fDefaultState, in_capacity);
    if (!cs)
        return sii_nil;
    return jsbFBindContext_NewBindStringCellString(self, cs);
}

void
jsbFBindString_TrimToLength(jsbFBindString *self, jsbFBindContext *in_ctx)
{
    jsFCellString_TrimToLength(jsFValue_GetString(self->fAnyValue), in_ctx->fDefaultState);
}

sii_int
jsbFBindString_Length(jsbFBindString *self)
{
    return jsFCellString_Length(jsFValue_GetString(self->fAnyValue));
}

sii_wchar *
jsbFBindString_GetBuffer(jsbFBindString *self)
{
    return jsFCellString_GetBuffer(jsFValue_GetString(self->fAnyValue));
}

sii_bool
jsbFBindString_AppendChar(jsbFBindString *self, jsbFBindContext *in_ctx, sii_int in_c)
{
    return jsFCellString_AppendChar(jsFValue_GetString(self->fAnyValue), in_ctx->fDefaultState, in_c);
}

sii_bool
jsbFBindString_AppendSS(jsbFBindString *self, jsbFBindContext *in_ctx, sii_wchar *in_s, sii_int in_len)
{
    return jsFCellString_AppendSS(jsFValue_GetString(self->fAnyValue), in_ctx->fDefaultState, in_s, in_len);
}

sii_bool
jsbFBindString_AppendSSA(jsbFBindString *self, jsbFBindContext *in_ctx, sii_char *in_s, sii_int in_len)
{
    return jsFCellString_AppendSSA(jsFValue_GetString(self->fAnyValue), in_ctx->fDefaultState, in_s, in_len);
}

sii_bool
jsbFBindString_AppendCS(jsbFBindString *self, jsbFBindContext *in_ctx, sii_wchar *in_s)
{
    return jsFCellString_AppendCS(jsFValue_GetString(self->fAnyValue), in_ctx->fDefaultState, in_s);
}

sii_bool
jsbFBindString_AppendCSA(jsbFBindString *self, jsbFBindContext *in_ctx, sii_char *in_s)
{
    return jsFCellString_AppendCSA(jsFValue_GetString(self->fAnyValue), in_ctx->fDefaultState, in_s);
}

sii_bool
jsbFBindString_AppendN(jsbFBindString *self, jsbFBindContext *in_ctx, sii_int in_n)
{
    return jsFCellString_AppendN(jsFValue_GetString(self->fAnyValue), in_ctx->fDefaultState, in_n);
}

sii_bool
jsbFBindString_AppendUN(jsbFBindString *self, jsbFBindContext *in_ctx, sii_word in_un)
{
    return jsFCellString_AppendUN(jsFValue_GetString(self->fAnyValue), in_ctx->fDefaultState, in_un);
}

sii_bool
jsbFBindString_AppendFBS(jsbFBindString *self, jsbFBindContext *in_ctx, jsbFBindString *in_s)
{
    return jsFCellString_AppendSS(jsFValue_GetString(self->fAnyValue), in_ctx->fDefaultState, jsbFBindString_GetBuffer(in_s), jsbFBindString_Length(in_s));
}

sii_bool
jsbFBindString_EqualSS(jsbFBindString *self, sii_wchar *in_s, sii_int in_len)
{
    return jsFCellString_EqualSS(jsFValue_GetString(self->fAnyValue), in_s, in_len);
}

sii_bool
jsbFBindString_IEqualSS(jsbFBindString *self, sii_wchar *in_s, sii_int in_len)
{
    return sii_uc_ss_istreq_ss(jsbFBindString_GetBuffer(self), jsbFBindString_Length(self), in_s, in_len);
}

sii_bool
jsbFBindString_EqualFBS(jsbFBindString *self, jsbFBindString *in_s)
{
    return jsFCellString_EqualFCS(jsFValue_GetString(self->fAnyValue), jsFValue_GetString(in_s->fAnyValue));
}

sii_bool
jsbFBindString_IEqualFBS(jsbFBindString *self, jsbFBindString *in_s)
{
    return sii_uc_ss_istreq_ss(jsbFBindString_GetBuffer(self), jsbFBindString_Length(self), jsbFBindString_GetBuffer(in_s), jsbFBindString_Length(in_s));
}

void
jsbFBindString_AddRef(jsbFBindString *self)
{
    jsbFBindAny_AddRef(sii_reint_cast(jsbFBindAny *, self));
}

void
jsbFBindString_DelRef(jsbFBindString *self)
{
    jsbFBindAny_DelRef(sii_reint_cast(jsbFBindAny *, self));
}

jsbFString *
jsbFBindString_GetString(jsbFBindString *self)
{
    jsFValue_ContextGCMark(self->fAnyValue);
    return sii_reint_cast(jsbFString *, jsFValue_GetString(self->fAnyValue));
}

