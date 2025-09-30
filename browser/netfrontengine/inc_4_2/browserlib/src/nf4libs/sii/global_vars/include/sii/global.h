/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SII_GLOBAL_H
#define SII_GLOBAL_H

enum {
    SII_PACKAGE_GLOBAL_LOG = 0,
    SII_PACKAGE_GLOBAL_MEMORY,
    SII_PACKAGE_GLOBAL_SOCKET,
    SII_PACKAGE_GLOBAL_GLOBAL_ENV,
    SII_PACKAGE_GLOBAL_URI,
    SII_PACKAGE_GLOBALS
};

extern void *gSii_Global[SII_PACKAGE_GLOBALS + 1];
#define sii_global_variable_get(in_n) (gSii_Global[(in_n)])
#define sii_global_variable_set(in_n, in_p) ((void)(gSii_Global[(in_n)] = (in_p)))

#endif
