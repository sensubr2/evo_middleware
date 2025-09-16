/****************************************************************************/ 
 /*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                  */
 /*                       SOFTWARE FILE/MODULE HEADER                        */
 /*                      Conexant Systems Inc. (c) 2004                      */
 /*                         All Rights Reserved                              */
 /****************************************************************************/
 /*
  * Filename: stbcfg.h
  *
  * Description: Top Level Set Top Box ConFiGuration File for C Files
  *
  * Author: Bobby Bradford
  *
  ****************************************************************************/
 /* $Id: stbcfg.h,v 1.2, 2004-10-14 16:19:48Z, Lucy Allevato$
  ****************************************************************************/ 


#ifndef __STBCFG_H__
#define __STBCFG_H__


/****************************************************************************
 * FIRST ... ALWAYS ... Get the HWCONFIG header for hardware level defintions
 ****************************************************************************/
   #include "hwconfig.h"


/****************************************************************************
 * SECOND ... Get the SWCONFIG header for software level definitions
 ****************************************************************************/
   #include "swconfig.h"


/****************************************************************************
 * THIRD ... Add new high-level configurations here, as they are defined
 ****************************************************************************/

/****************************************************************************
 * FOURTH ... Include toolchain-specific macro definitions
 ****************************************************************************/
   #include "toolchain.h"

#endif   /* #ifndef __STBCFG_H__ */

/****************************************************************************
 * Modifications:
 * $Log: 
 *  3    mpeg      1.2         10/14/2004 11:19:48 AM Lucy Allevato   CR(s) 
 *        11053 : Cosmetic changes
 *  2    mpeg      1.1         7/19/2004 3:20:08 PM   Dave Wilson     CR(s) 
 *        9762 : Pulled in toolchain.h to pick up the macros necessary to 
 *        define packed structures.
 *  1    mpeg      1.0         3/29/2004 9:15:52 PM   Joe Kroesche    CR(s) 
 *        8697 : top level configuration header (for C)
 * $
 *
 ****************************************************************************/ 

