/*                                                                            */
/* OSTYPE.H  - TYPES header file                                              */
/*                                                                            */
/*   EBS - RTIP                                                               */
/*                                                                            */
/*   Copyright Peter Van Oudenaren , 1993                                     */
/*   All rights reserved.                                                     */
/*   This code may not be redistributed in source or linkable object form     */
/*   without the consent of its author.                                       */
/*                                                                            */
/*    Module description:                                                     */
/*        This file contains defines, types and includes for specific kernels */
/*                                                                            */

#ifndef __RTIP_TYPES__
#define __RTIP_TYPES__ 1

/* ********************************************************************   */
/* SET DEFINES FOR RTFS or ERTFS                                          */
/* ********************************************************************   */
#if (defined(INCLUDE_ERTFS) || defined(INCLUDE_ORTFS))
#define INCLUDE_RTFS 1
#else
#define INCLUDE_RTFS 0
#endif


/* ********************************************************************   */
/* SET DEFINES FOR KERNEL BASED UPON KERNEL AND COMPILER                  */
/* ********************************************************************   */

/* ********************************************************************   */
/* ********************************************************************   */


/* ********************************************************************   */
/* INCLUDES                                                               */
/* ********************************************************************   */
/*
** #include  "xxxxx.h"     - Include kernel header file 
*/

/* ********************************************************************   */
/* MALLOC                                                                 */
/* ********************************************************************   */

/* specify whether to dynamically allocate packets at init time or   */
/* to declare them as global arrays where:                           */
/*   1=malloc packets at initialization time                         */
/*   0=declare packets as global array                               */
#define MALLOC_PACKET_INIT 0

/* ********************************************************************   */
/* this must be included here to have the definitions of and       */
/* const                                                            */

/* ********************************************************************   */
/* TYPES                                                                  */
/* ********************************************************************   */
/*
**             ** Typedefs that wont need changing          ** 
** byte            - Unsigned char
** word            - Unsigned short
** dword           - Unsigned long
** BOOLEAN         - int
*/


typedef unsigned char byte;     /* Don't change */
typedef unsigned short word;    /* Don't change */

#ifdef ENABLE_LP64_SUPPORT
typedef uint32_t dword;
#else
typedef unsigned long dword;    /* Don't change */
#endif

#ifndef _UCOS  /* UCOS defines boolean as enum */
  /* WINNT defines boolean as a byte    */
  #define TRUE  1               /* Don't change */
  #define FALSE 0               /* Don't change */
	typedef int  BOOLEAN;         /* Don't change */
#endif

/* *******************************************************************   */
/* ********************************************************************  */
/* DERIVED TYPES                                                         */
/* *******************************************************************   */
/* ********************************************************************  */

/* Derived types. These are derived from the values above and
   should not be changed */
typedef byte  * PFBYTE;
typedef int   * PFINT;
typedef word  * PFWORD;
typedef long  * PFLONG;
typedef dword * PFDWORD;
typedef char  * PFCHAR;
typedef void  * PFVOID;
typedef const char  * PFCCHAR;
typedef const byte  * PFCBYTE;
typedef const void  * PFCVOID;

/* RTIP calls calls interrupts as normal 'C' functions. Code in 
   os_port.c converts the isr layer to 'C' and calls the device specific
   interrupt service routine */
typedef void (*RTIPINTFN_POINTER)(int);

/* RTIP's os_spawn_task() calls spanws tasks that ultimately call functions
  of type void func(void). This is a pointer to a function of that type
  and is used in the argument list to os_spawn_task() */
typedef void (*PEBS_TASKENTRY)(void);

#endif      /* __RTIP_TYPES__ */

