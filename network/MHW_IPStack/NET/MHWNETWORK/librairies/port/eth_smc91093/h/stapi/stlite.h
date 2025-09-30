/************************************************************************
File Name   : stlite.h

Description : Includes all stlite header files, so that drivers & applications
              need only include this file.

Copyright (C) 2000 STMicroelectronics

Revision History:

    18/05/00    Redefined legacy boolean type to bool when compiling with
                C++.

    18/04/01    Added ST20/ST40 compatibility definitions

Reference   :

************************************************************************/


#ifndef __STLITE_H
#define __STLITE_H

#include <interrup.h>
#include <kernel.h>
#include <message.h>
#include <ostime.h>
#include <partitio.h>
#include <semaphor.h>
#include <task.h>

#ifdef __cplusplus
extern "C" {
#endif

/* fix for DCU 1.8.1 - different number of parameters */
#if OS20_VERSION_MAJOR >= 2 && OS20_VERSION_MINOR >= 7
  #define interrupt_status(a,b) interrupt_status(a,b,0)
#endif

/* The following is required for (legacy) PTI and TestTool compatibility,
  which require the identifiers boolean, true, and false */

/* DIGIwright fix for BOOL problem - 5/3/2001 */
#ifdef USE_INTERNAL_BOOLEANS
#ifdef __cplusplus
/* true and false are already defined. Define the type the same size
  as under C compilation below (DDTS 18417) */
typedef int boolean;
#else
#if !defined(true) && !defined(false)
typedef enum { false = 0, true = 1 } boolean;
#endif
#endif
#endif /*  USE_INTERNAL_BOOLEANS */

/****************************************************************************
 Toolset compatibility issues 
****************************************************************************/

/* ST20/ST40 __inline compatibility */
#ifndef __inline
#ifdef ARCHITECTURE_ST40
#define __inline __inline__
#endif
#endif
#ifdef __cplusplus
}
#endif

#endif /* __STLITE_H */
