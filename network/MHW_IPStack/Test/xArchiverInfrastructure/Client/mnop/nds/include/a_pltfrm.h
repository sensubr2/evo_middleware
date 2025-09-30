/*
 * ---------------------------------------------------------------------------
 *             Copyright (c) 2000, NDS-TI ltd.
 * ---------------------------------------------------------------------------
 *
 *     Created by Leonid Sandler, Jerusalem, April, 2000.
 *
 * ----------------------------------------------------------------------------
 * Date: 09/04/2000
 * Revision: 1.0
 * File: a_pltfrm.h
 * ---------------------------------------------------------------------------
 */

#ifndef H_A_PLTFRM
#define H_A_PLTFRM

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif

#ifndef PROTOMAK
#define zero

#define tab_platform_number        9

#define OPENTV_F(r,f,a) f##_token,

enum {
#include "l_pltfrm.h"
};
#undef OPENTV_F

#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, tab_platform_number, f##_token)

#include "l_pltfrm.h"

#undef OPENTV_F

#endif /* PROTOMAK */

#include "o_pltfrm.h"

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* H_A_PLTFRM */

