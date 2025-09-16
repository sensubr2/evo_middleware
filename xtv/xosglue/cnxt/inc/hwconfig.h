/****************************************************************************/
/*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                  */
/*                       SOFTWARE FILE/MODULE HEADER                        */
/*                    Conexant Systems Inc. (c) 1998 - 2004                 */
/*                              Austin, TX                                  */
/*                         All Rights Reserved                              */
/****************************************************************************/
/*
 * Filename:        hwconfig.h
 *
 *
 * Description:     Public header file containing labels for all the
 *                  hardware configuration values passed into code
 *                  during compilation using the config file mechanism
 *
 *
 * Author:          Dave Wilson
 *
 ****************************************************************************/
/* $Id: hwconfig.h,v 1.14, 2005-07-12 15:15:32Z, Bobby Bradford$
 ****************************************************************************/

#ifndef __STBCFG_H__
   /* Should generate a "warning" here*/
   #include "stbcfg.h"
#endif   /*#ifndef __STBCFG_H__*/

#ifndef  __HWCONFIG_H__
#define  __HWCONFIG_H__

/********************************************************************************/
/********************************************************************************/
/**                                                                            **/
/** It is ABSOLUTELY VITAL that definitions in this file match definitions of  **/
/** the same label in HWCONFIG.VXA and HWCONFIG.A!!!!!! If this is not the     **/
/** case, build inconsistencies will occur.                                    **/
/**                                                                            **/
/********************************************************************************/
/********************************************************************************/


/****************************************************************************/
/*                                                                          */
/* This file contains definitions for all the strings that may be passed in */
/* Conexant build process configuration files. Labels are passed to source  */
/* files using -D<label>=<value> command line switches and source files     */
/*                                                                          */
/****************************************************************************/


#include "warnfix.h"

/****************************************************************************/
/*                                                                          */
/* Hardware register access macros                                          */
/*                                                                          */
/****************************************************************************/

#define RMO(y)                   ( ((y) & 0x00000001) ?  0 : \
                                   ( ((y) & 0x00000002) ?  1 : \
                                     ( ((y) & 0x00000004) ?  2 : \
                                       ( ((y) & 0x00000008) ?  3 : \
                                         ( ((y) & 0x00000010) ?  4 : \
                                           ( ((y) & 0x00000020) ?  5 : \
                                             ( ((y) & 0x00000040) ?  6 : \
                                               ( ((y) & 0x00000080) ?  7 : \
                                                 ( ((y) & 0x00000100) ?  8 : \
                                                   ( ((y) & 0x00000200) ?  9 : \
                                                     ( ((y) & 0x00000400) ? 10 : \
                                                       ( ((y) & 0x00000800) ? 11 : \
                                                         ( ((y) & 0x00001000) ? 12 : \
                                                           ( ((y) & 0x00002000) ? 13 : \
                                                             ( ((y) & 0x00004000) ? 14 : \
                                                               ( ((y) & 0x00008000) ? 15 : \
                                                                 ( ((y) & 0x00010000) ? 16 : \
                                                                   ( ((y) & 0x00020000) ? 17 : \
                                                                     ( ((y) & 0x00040000) ? 18 : \
                                                                       ( ((y) & 0x00080000) ? 19 : \
                                                                         ( ((y) & 0x00100000) ? 20 : \
                                                                           ( ((y) & 0x00200000) ? 21 : \
                                                                             ( ((y) & 0x00400000) ? 22 : \
                                                                               ( ((y) & 0x00800000) ? 23 : \
                                                                                 ( ((y) & 0x01000000) ? 24 : \
                                                                                   ( ((y) & 0x02000000) ? 25 : \
                                                                                     ( ((y) & 0x04000000) ? 26 : \
                                                                                       ( ((y) & 0x08000000) ? 27 : \
                                                                                         ( ((y) & 0x10000000) ? 28 : \
                                                                                           ( ((y) & 0x20000000) ? 29 : \
                                                                                             ( ((y) & 0x40000000) ? 30 : \
                                                                                               ( ((y) & 0x80000000) ? 31 : 0 ))))))))))))))))))))))))))))))))

/*
 * Access macros used to get, set/clear bits within a hardware register.
 * These macros *do not* perform any automatic shifting of bits and are
 * meant to be used with bit definitions which include their encoded bit
 * position within the register definition (e.g. an enable bit).
 */
#define CNXT_GET(reg,mask)               (*(LPREG)(reg) & (mask))
#define CNXT_SET(reg,mask,val)           (*(LPREG)(reg)) =                     \
                                  ((*(LPREG)(reg) & ~(mask)) | ((val) & (mask)))

/*
 * Access macros used to get & set a numerical value within a hardware
 * register.  These macros perform automatic shifting (based on the mask)
 * of the numerical value used.  These macros are useful for setting a
 * numerical value into a multi-bit contiguous field within a register.
 */
#define CNXT_GET_VAL(reg,mask)           ((*(LPREG)(reg) & (mask)) >> RMO(mask))
#define CNXT_SET_VAL(reg,mask,val)       (*(LPREG)(reg)) =                     \
                   ((*(LPREG)(reg) & ~(mask)) | (((unsigned long)(val) << RMO(mask)) & (mask)))

typedef unsigned long   HW_DWORD;      /* was u_int32; */
typedef unsigned short  HW_WORD;       /* was u_int16; */
typedef unsigned char   HW_BYTE;       /* was u_int8; */
typedef unsigned int    HW_BOOL;       /* was bool; */
typedef void            HW_VOID;

/********************************************************************************/
/* The following header file, generated automatically from HWCONFIG.CFG during  */
/* the build process, contains definitions of all the values that can be        */
/* taken by all config file keys.                                               */
/********************************************************************************/
#include "hwopts.h"

/***************************************/
/* Include Vendor Specific Definitions */
/* For runtime selection, all files    */
/* must be included.  If a compile-time*/
/* solution is used, specific vendor   */
/* files can be added or removed here. */
/***************************************/
#include <conexant.h>

/****************************************************************************/
/* Here, include the BOXCFG file, translated from the CONFIG file           */
/*                                                                          */
/* NOTE:  All FEATURE type definitions must have been defined before this   */
/*    file is included.  The only thing after this line should be the       */
/*    assignment of default values                                          */
/*                                                                          */
/****************************************************************************/
#include "boxcfg.h"

/****************************************************************************/
/* Here, all newly defined FEATURE (from CONFIG files) must be assigned a   */
/* default value.                                                           */
/*                                                                          */
/* NOTE:  All default values should be assigned such that the behavior for  */
/*    the specific feature will revert to Colorado/Klondike type behavior   */
/*                                                                          */
/* There MUST not be ANY chip-specific default values defined here.         */
/* They should ONLY be defined in each chip header file.                    */
/****************************************************************************/

/* This file is generated automatically from HWCONFIG.CFG during the */
/* build process.                                                    */
#include "hwdefault.h"

/************************************************************************/
/* Some helper macros that depend upon definitions from the main config */
/* file and the current hardware config file.                           */
/************************************************************************/

#if ( ( I2C_ADDR_CX24116_1 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24116_2 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24116_3 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24116_4 != NOT_PRESENT) )
   #if ( PHANTOM_HW_REVISION == PHANTOM_HW_REVISION_A ) || \
       ( PHANTOM_HW_REVISION == PHANTOM_HW_REVISION_ALL )
      #define SAT_DEMOD_TYPE_PHANTOM_REV_A (1)
   #else
      #define SAT_DEMOD_TYPE_PHANTOM_REV_A (0)
   #endif
   #if ( PHANTOM_HW_REVISION == PHANTOM_HW_REVISION_B ) || \
       ( PHANTOM_HW_REVISION == PHANTOM_HW_REVISION_ALL )
      #define SAT_DEMOD_TYPE_PHANTOM (1)
   #else
      #define SAT_DEMOD_TYPE_PHANTOM (0)
   #endif
#else
   #define SAT_DEMOD_TYPE_PHANTOM (0)
   #define SAT_DEMOD_TYPE_PHANTOM_REV_A (0)
#endif

#if ( ( I2C_ADDR_CX24114_1 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24114_2 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24114_3 != NOT_PRESENT) )
   #define SAT_DEMOD_TYPE_MUSTANG (1)
#else
   #define SAT_DEMOD_TYPE_MUSTANG (0)
#endif

#if ( ( I2C_ADDR_CX24130_1 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24130_2 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24130_3 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24130_4 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24123_1 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24123_2 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24123_3 != NOT_PRESENT) || \
      ( I2C_ADDR_CX24123_4 != NOT_PRESENT) )
   #define SAT_DEMOD_TYPE_COBRA (1)
#else
   #define SAT_DEMOD_TYPE_COBRA   (0)
#endif
   
#if ( ( I2C_ADDR_CX22702_1 != NOT_PRESENT) || \
      ( I2C_ADDR_CX22702_2 != NOT_PRESENT) )
   #define CX22702_DRIVER (1)
#else
   #define CX22702_DRIVER (0)
#endif

#define  FRONT_PANEL_IS_SCANBTN  \
 ( (FRONT_PANEL_KEYPAD_TYPE == FRONT_PANEL_KEYPAD_TRINITY) || \
   (FRONT_PANEL_KEYPAD_TYPE == FRONT_PANEL_KEYPAD_APEX)    || \
   (FRONT_PANEL_KEYPAD_TYPE == FRONT_PANEL_KEYPAD_CUSTOM_1)    || \
   (FRONT_PANEL_KEYPAD_TYPE == FRONT_PANEL_KEYPAD_GPIO) )

/***************************************************************/
/* Include the automatically generated file which pulls in the */
/* appropriate chip header file.                               */
/*                                                             */
/* This MUST follow the box configuration file inclusion AND   */
/* the default configuration definitions.                      */
/*                                                             */
/* There MUST not be ANY chip-specific default values defined  */
/* here. They should ONLY be defined in each chip header file. */
/***************************************************************/
#include "chiphdr.h"

#endif   /* #ifndef  __HWCONFIG_H__ */

/****************************************************************************
 * Modifications:
 * $Log: 
 *  15   mpeg      1.14        7/12/2005 10:15:32 AM  Bobby Bradford  CR(s) 
 *        14959 : Add CUSTOM_1 keypad type to "IS SCAN TYPE" macro definition
 *  14   mpeg      1.13        6/21/2005 7:23:21 AM   Steve Glennon   CR(s) 
 *        14739 : Put in #else cases for the situations where none of the 
 *        phantom demod addresses were populated to set SAT_DEMOD_TYPE_PHANTOM*
 *         values as 0.
 *        
 *        
 *  13   mpeg      1.12        5/9/2005 7:03:19 PM    Chingling Wang  CR(s) 
 *        14053 : remove BITFIELDS
 *  12   mpeg      1.11        5/9/2005 2:05:51 PM    Steven Jones    CR(s) 
 *        14051 : Add control for Phantom demod driver type.
 *  11   mpeg      1.10        3/10/2005 3:49:08 PM   Dave Wilson     CR(s) 
 *        13298 : Updated the definition of FRONT_PANEL_IS_SCANBTN to include 
 *        the new keypad type FRONT_PANEL_KEYPAD_GPIO.
 *  10   mpeg      1.9         3/9/2005 6:56:03 AM    Steven Jones    CR(s) 
 *        13276 : Stop referring to non-existent I2C_ADDR_CX22702_3 label.
 *  9    mpeg      1.8         3/9/2005 6:39:10 AM    Steven Jones    CR(s) 
 *        13276 : Add 'detection' macro for presence of CX22702 demod and its 
 *        driver.
 *  8    mpeg      1.7         1/24/2005 6:35:16 PM   Steve Glennon   CR(s) 
 *        12790 12791 : Changed such that definition of any of the CX24123 I2C 
 *        addresses causes SAT_DEMOD_TYPE_COBRA to be set to 1, causing 
 *        inclusion of Cobra (CX24123/CX24123) demod support.
 *        
 *        Previously this was only done if CX24130 demod addresses were 
 *        specified.
 *        
 *        
 *  7    mpeg      1.6         11/22/2004 11:23:17 AM Steven Jones    CR(s) 
 *        11774 11773 : Change definition of satellite types to allow multiple 
 *        types in one box.
 *  6    mpeg      1.5         11/5/2004 11:31:48 AM  Craig Dry       CR(s) 
 *        11493 11494 : Fixes a build warning that would've executed 
 *        incorrectly.
 *  5    mpeg      1.4         10/29/2004 6:36:09 AM  Ian Mitchell    CR(s) 
 *        10377 : Added macros to define the satellite demod type and removed 
 *        now unused macros.
 *        
 *  4    mpeg      1.3         10/14/2004 11:19:21 AM Lucy Allevato   CR(s) 
 *        11053 : Cosmetic changes
 *  3    mpeg      1.2         7/29/2004 4:44:20 PM   Angela Swartz   CR(s) 
 *        9835 : 
 *        Took out TV Encoder related options
 *  2    mpeg      1.1         5/28/2004 11:37:42 AM  Billy Jackman   CR(s) 
 *        9284 : Remove Trinity-specific definition.
 *  1    mpeg      1.0         3/29/2004 9:09:27 PM   Joe Kroesche    CR(s) 
 *        8697 : C header for hwconfig options
 * $
 *
 ****************************************************************************/ 


