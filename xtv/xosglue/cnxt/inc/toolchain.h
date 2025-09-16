/****************************************************************************/
/*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                  */
/*                       SOFTWARE FILE/MODULE HEADER                        */
/*                   Conexant Systems Inc. (c) 1998 - 2004                  */
/*                            All Rights Reserved                           */
/****************************************************************************/
/*
 * Filename:       toolchain.h
 *
 *
 * Description:    Toolchain-specific macro definitions
 *
 *
 * Author:         Dave Wilson
 *
 ****************************************************************************/
/* $Id: toolchain.h,v 1.2, 2005-01-26 18:27:38Z, Miles Bintz$
 ****************************************************************************/
#ifndef _TOOLCHAIN_H_
#define _TOOLCHAIN_H_

/*******************************************************************************/
/* Structure packing control                                                   */
/*                                                                             */
/* Different toolchains control packed structure generation in many different  */
/* ways. We define macros that are used in header files to prevent the need to */
/* edit the header if and when new toolchains are supported.                   */
/*******************************************************************************/
#if (ARM_TOOLKIT == ADS) || (ARM_TOOLKIT == SDT)

#define PACKED_STRUCT             typedef __packed struct
#define PACKED_MEMBER(type, name) type name;
#define PACKED_STRUCT_NAME(name)  name;

#endif /* ARM toolchains */

#if (ARM_TOOLKIT == WRGCC) || (ARM_TOOLKIT == GNUGCC)

#define PACKED_STRUCT             typedef struct
#define PACKED_MEMBER(type, name) type name __attribute__ ((packed));
#define PACKED_STRUCT_NAME(name) __attribute__ ((packed)) name;;

#endif /* GNU toolchains */

#endif /* _TOOLCHAIN_H_ */

/****************************************************************************
 * Modifications:
 * $Log: 
 *  3    mpeg      1.2         1/26/2005 12:27:38 PM  Miles Bintz     CR(s) 
 *        12821 : gcc was ignoring the packed attribute for packed structure 
 *        types in edwards/include/toolchain.h . fixed the syntax of the 
 *        statement (not sure why gcc didn't complain...)
 *  2    mpeg      1.1         10/14/2004 11:20:57 AM Lucy Allevato   CR(s) 
 *        11053 : Cosmetic changes
 *  1    mpeg      1.0         7/19/2004 3:19:41 PM   Dave Wilson     CR(s) 
 *        9762 : Header containing toolchain-specific macros to define such 
 *        things as packed structures.
 * $ 
 *
 ****************************************************************************/

