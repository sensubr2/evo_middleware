/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef JSB_JSBINDING_H
#include <jsb/jsbinding.h>
#endif

jsbFBindString *
jsbFBindContext_NewBindStringSS(jsbFBindContext *self, sii_wchar *in_s, sii_int in_len)
{
    return jsFState_NewCellFixedStringSS(self->fDefaultState, in_s, in_len);
}

jsbFBindString *
jsbFBindContext_NewBindStringCS(jsbFBindContext *self, sii_wchar *in_s)
{
    return jsbFBindContext_NewBindStringSS(self, in_s, sii_uc_strlen(in_s));
}

jsbFBindString *
jsbFBindContext_NewBindStringSSA(jsbFBindContext *self, sii_char *in_s, sii_int in_len)
{
    return jsFState_NewCellFixedStringSSA(self->fDefaultState, in_s, in_len);
}

jsbFBindString *
jsbFBindContext_NewBindStringCSA(jsbFBindContext *self, sii_char *in_s)
{
    return jsFState_NewCellFixedStringSSA(self->fDefaultState, in_s, sii_ac_strlen(in_s));
}

jsbFBindString *
jsbFBindContext_NewBindStringFS(jsbFBindContext *self, FString *in_s)
{
    return jsFState_NewCellFixedStringFS(self->fDefaultState, in_s);
}

jsbFBindString *
jsbFBindContext_NewBindStringN(jsbFBindContext *self, sii_int in_n)
{
    return jsFState_NewCellFixedStringN(self->fDefaultState, in_n);
}

jsbFBindString *
jsbFBindContext_NewBindStringUN(jsbFBindContext *self, sii_word in_un)
{
    return jsFState_NewCellFixedStringUN(self->fDefaultState, in_un);
}

jsbFBindString *
jsbFBindContext_NewBindString(jsbFBindContext *self, sii_int in_capacity)
{
    return jsFState_NewCellString(self->fDefaultState, in_capacity);
}

void
jsbFBindString_TrimToLength(jsbFBindString *self, jsbFBindContext *in_ctx)
{
    jsFCellString_TrimToLength(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState);
}

sii_int
jsbFBindString_Length(jsbFBindString *self)
{
    return jsFCellString_Length(sii_reint_cast(jsFCellString *, self));
}

sii_wchar *
jsbFBindString_GetBuffer(jsbFBindString *self)
{
    return jsFCellString_GetBuffer(sii_reint_cast(jsFCellString *, self));
}

sii_bool
jsbFBindString_AppendChar(jsbFBindString *self, jsbFBindContext *in_ctx, sii_int in_c)
{
    return jsFCellString_AppendChar(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_c);
}

sii_bool
jsbFBindString_AppendSS(jsbFBindString *self, jsbFBindContext *in_ctx, sii_wchar *in_s, sii_int in_len)
{
    return jsFCellString_AppendSS(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_s, in_len);
}

sii_bool
jsbFBindString_AppendSSA(jsbFBindString *self, jsbFBindContext *in_ctx, sii_char *in_s, sii_int in_len)
{
    return jsFCellString_AppendSSA(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_s, in_len);
}

sii_bool
jsbFBindString_AppendCS(jsbFBindString *self, jsbFBindContext *in_ctx, sii_wchar *in_s)
{
    return jsFCellString_AppendCS(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_s);
}

sii_bool
jsbFBindString_AppendCSA(jsbFBindString *self, jsbFBindContext *in_ctx, sii_char *in_s)
{
    return jsFCellString_AppendCSA(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_s);
}

sii_bool
jsbFBindString_AppendN(jsbFBindString *self, jsbFBindContext *in_ctx, sii_int in_n)
{
    return jsFCellString_AppendN(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_n);
}

sii_bool
jsbFBindString_AppendUN(jsbFBindString *self, jsbFBindContext *in_ctx, sii_word in_un)
{
    return jsFCellString_AppendUN(sii_reint_cast(jsFCellString *, self), in_ctx->fDefaultState, in_un);
}

sii_bool
jsbFBindString_EqualSS(jsbFBindString *self, sii_wchar *in_s, sii_int in_len)
{
    return jsFCellString_EqualSS(sii_reint_cast(jsFCellString *, self), in_s, in_len);
}

sii_bool
jsbFBindString_IEqualSS(jsbFBindString *self, sii_wchar *in_s, sii_int in_len)
{
    return sii_uc_ss_istreq_ss(jsbFBindString_GetBuffer(self), jsbFBindString_Length(self), in_s, in_len);
}

sii_bool
jsbFBindString_EqualFBS(jsbFBindString *self, jsbFBindString *in_s)
{
    return jsFCellString_EqualFCS(sii_reint_cast(jsFCellString *, self), sii_reint_cast(jsFCellString *, in_s));
}

sii_bool
jsbFBindString_IEqualFBS(jsbFBindString *self, jsbFBindString *in_s)
{
    return sii_uc_ss_istreq_ss(jsbFBindString_GetBuffer(self), jsbFBindString_Length(self), jsbFBindString_GetBuffer(in_s), jsbFBindString_Length(in_s));
}

void
jsbFBindString_AddRef(jsbFBindString *self)
{
    jsFCell_LocalMark(&self->b);
}

void
jsbFBindString_DelRef(jsbFBindString *self)
{
}

