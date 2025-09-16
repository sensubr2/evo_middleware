/****************************************************************************/
/*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                  */
/*                       SOFTWARE FILE/MODULE HEADER                        */
/*                   Conexant Systems Inc. (c) 1998 - 2004                  */
/*                            All Rights Reserved                           */
/****************************************************************************/
/*
 * Filename:       basetype.h
 *
 *
 * Description:    Base data types used by Conexant driver software
 *
 *
 * Author:         Dave Wilson
 *
 ****************************************************************************/
/* $Id: basetype.h,v 1.2, 2004-10-14 16:17:05Z, Lucy Allevato$
 ****************************************************************************/

#ifndef _BASETYPE_H_
#define _BASETYPE_H_

typedef unsigned long long u_int64;
typedef unsigned long u_int32;
typedef unsigned short u_int16;
typedef unsigned char u_int8;
typedef unsigned int bool;
typedef void *voidF;

/* This pointer type is needed such that kernel-headers can be shared with */
/* user-space code. Note that kernel and physical pointer types will NEVER */
/* be used in user space so are not included here.                         */
typedef void *UVMPTR;

#if !defined(TYPEDEF_H) /* added to keep softmodem code common */
typedef signed long long int64;
typedef signed long int32;
typedef signed short int16;
typedef signed char int8;

typedef unsigned long uint64;
typedef unsigned long uint32;
typedef unsigned short uint16;
typedef unsigned char uint8;
#endif

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#endif /* _BASETYPE_H_ */

/****************************************************************************
 * Modifications:
 * $Log: 
 *  3    mpeg      1.2         10/14/2004 11:17:05 AM Lucy Allevato   CR(s) 
 *        11053 : Deleted legacy code
 *  2    mpeg      1.1         1/22/2004 5:16:05 PM   Dave Wilson     CR(s) 
 *        8260 : Modifications as a result of writing VM Driver Design 
 *        Guidelines document.
 *        
 *  1    mpeg      1.0         1/21/2004 3:25:59 PM   Dave Wilson     CR(s) 
 *        8260 : Basic data type definitions used by Conexant driver software.
 * $
 *
 ****************************************************************************/


