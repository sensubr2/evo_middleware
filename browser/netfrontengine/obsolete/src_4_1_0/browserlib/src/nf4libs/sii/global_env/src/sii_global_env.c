/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/global_env.h>
#include <sii/memory.h>

static FGlobalEnv *
FGlobalEnv_New(void)
{
    FGlobalEnv *o;

    o = sii_memory_alloc(sii_sizeof(FGlobalEnv));
    if (!o)
        return sii_nil;
    if (!FVarBag_Initialize(&o->fVarBag)) {
        sii_memory_free(o);
        return sii_nil;
    }
    return o;
}

static void
FGlobalEnv_Delete(FGlobalEnv *self)
{
    FVarBag_Finalize(&self->fVarBag);
    sii_memory_free(self);
}

sii_bool
sii_package_global_env_initialize(void)
{
    FGlobalEnv *env;

    env = FGlobalEnv_New();
    if (!env)
        return sii_false;
    sii_global_variable_set(SII_PACKAGE_GLOBAL_GLOBAL_ENV, env);
    return sii_true;
}

void
sii_package_global_env_finalize(void)
{
    FGlobalEnv_Delete(sii_global_variable_get(SII_PACKAGE_GLOBAL_GLOBAL_ENV));
}

