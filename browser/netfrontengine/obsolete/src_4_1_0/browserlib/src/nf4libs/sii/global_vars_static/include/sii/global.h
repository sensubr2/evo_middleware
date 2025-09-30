/*
 * global.h
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 */


/* This file is made by GlobalVars.py.  DO NOT MODIFY. */

#ifndef SII_GLOBAL_H
#define SII_GLOBAL_H

enum {
    SII_PACKAGE_GLOBAL_GLOBAL_ENV = 0,
    SII_PACKAGE_GLOBAL_URI,
    SII_PACKAGE_GLOBAL_RESOLVER,
    SII_PACKAGE_GLOBAL_TIMER,
    SII_PACKAGE_GLOBAL_JOB,
    SII_PACKAGE_GLOBAL_SOCKET,
    SII_PACKAGE_GLOBALS
};

extern void *gSii_Global[SII_PACKAGE_GLOBALS + 1];

#define sii_global_variable_get(in_n) (gSii_Global[(in_n)])
#define sii_global_variable_set(in_n, in_p) ((void)(gSii_Global[(in_n)] = (in_p)))

#endif
