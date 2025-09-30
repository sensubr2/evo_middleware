/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_GLOBAL_ENV_H
#define SII_GLOBAL_ENV_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_GLOBAL_H
#include <sii/global.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif

SII_BEGIN_C_LINKAGE


struct FGlobalEnv_ {
    FVarBag fVarBag;
};
typedef struct FGlobalEnv_ FGlobalEnv;

#define FGlobalEnv_GlobalEnv() ((FGlobalEnv *)sii_global_variable_get(SII_PACKAGE_GLOBAL_GLOBAL_ENV))
#define FGlobalEnv_VarBag() (&FGlobalEnv_GlobalEnv()->fVarBag)


SII_END_C_LINKAGE

#endif
