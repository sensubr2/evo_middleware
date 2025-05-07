/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC Windowing
*  File Name           :    caVinci.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Fri 22 April 2005
*
*  Description         :    Closed Captioning Window Manager
*                      :    Based on daVinci3.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.4  $$Author:   parsonsn  $$Date:   Apr 11 2007 09:16:02  $
*
******************************************************************************/

#ifndef __cavinci_h__
#define __cavinci_h__

#include "type.h"
/* ************************************************************************ */

#ifdef __cplusplus
extern "C" {
#endif

/* ************************************************************************ */

#define		ERR_CAVINCI_OK							(0x00000)
#define		ERR_CAVINCI_FAILED						(0x0FFFF)

#define		ERR_CAVINCI								(0x01000)
#define		ERR_CAVINCI_NOMEM						(ERR_CAVINCI + 0x0001)
#define		ERR_CAVINCI_BADPARAM					(ERR_CAVINCI + 0x0002)
#define		ERR_CAVINCI_BADDRIVER					(ERR_CAVINCI + 0x0003)
#define		ERR_CAVINCI_SCREENSIZE					(ERR_CAVINCI + 0x0004)
#define		ERR_CAVINCI_NOFONT						(ERR_CAVINCI + 0x0005)
#define		ERR_CAVINCI_IMAGE_DECODE				(ERR_CAVINCI + 0x0006)
#define		ERR_CAVINCI_BLIT_ROTATION_NOT_SUPPORTED	(ERR_CAVINCI + 0x0007)
#define		ERR_CAVINCI_BLIT_SOURCE_SIZE_ERROR		(ERR_CAVINCI + 0x0008)
#define		ERR_CAVINCI_BLIT_SCALING_NOT_SUPPORTED	(ERR_CAVINCI + 0x0009)
#define		ERR_CAVINCI_UNIMPLEMENTED				(ERR_CAVINCI + 0x000A)
#define		ERR_CAVINCI_READPOINTER_ALLREADY_SET	(ERR_CAVINCI + 0x000B)
#define		ERR_CAVINCI_NOT_EXCLUSIVE				(ERR_CAVINCI + 0x000C)
#define		ERR_CAVINCI_NO_ACTION					(ERR_CAVINCI + 0x000D)
#define		ERR_CAVINCI_BLOCKED_BY_EXCLUSIVE_APP	(ERR_CAVINCI + 0x000E)
#define		ERR_CAVINCI_BAD_LAYER_CELL_SIZE			(ERR_CAVINCI + 0x000F)
#define		ERR_CAVINCI_BAD_LAYER_SEQUENCE			(ERR_CAVINCI + 0x0010)
#define		ERR_CAVINCI_BAD_WINDOW_HANDLE			(ERR_CAVINCI + 0x0011)
#define		ERR_CAVINCI_GLYPH_TOO_BIG				(ERR_CAVINCI + 0x0012)
#define		ERR_CAVINCI_NOT_SUPPORTED				(ERR_CAVINCI + 0x0013)
#define		ERR_CAVINCI_BUSY						(ERR_CAVINCI + 0x0014)
#define		ERR_CAVINCI_NOACCESS					(ERR_CAVINCI + 0x0015)
#define		ERR_CAVINCI_TOO_MANY_WINDOWS			(ERR_CAVINCI + 0x0016)
#define		ERR_CAVINCI_IS_PAINTING					(ERR_CAVINCI + 0x0017)
#define		ERR_CAVINCI_ILLEGAL_POSITION			(ERR_CAVINCI + 0x0018)
#define		ERR_CAVINCI_ILLEGAL_SIZE				(ERR_CAVINCI + 0x0019)
#define		ERR_CAVINCI_ILLEGAL_RESIZE				(ERR_CAVINCI + 0x001A)
#define		ERR_CAVINCI_WINDOW_AS_SOURCE_ILLEGAL	(ERR_CAVINCI + 0x001B)

/* ************************************************************************ */

typedef void *hCavinciCanvas;
typedef void *hCavinciWindow;

/* ************************************************************************ */


/* ***************************************************************************

  Windows : Generic

*************************************************************************** */

/**
 * Basically a unique ID that identifies the "caller" 
 */
typedef unsigned int CC_WINDOW_MANAGER_CLIENT_ID;


/* Window Z-order management */
typedef enum
{
    eCavinciZorder_AfterWindow,
    eCavinciZorder_Top,
    eCavinciZorder_Bottom
} CavinciZorder;

/* CQ86117 - Howard Teece - 07 April 2006
 * These functions are now static within CaVinci and called via a jump table
 */

/* CQ86117 - Howard Teece - 07 April 2006
 * Define common types for use by caVinci
 */

typedef CC_WINDOW_MANAGER_CLIENT_ID CCIF_CLIENT_HANDLE;
typedef hCavinciWindow CCIF_WINDOW_HANDLE;
typedef hCavinciCanvas CCIF_CANVAS_HANDLE;
typedef CavinciZorder CCIF_Z_ORDER_HANDLE;

#define     ERR_CCIF_OK         ERR_CAVINCI_OK
#define     ERR_CCIF_FAILED     ERR_CAVINCI_FAILED

#define     CCIF_Z_ORDER_BOTTOM   eCavinciZorder_Bottom
#define     CCIF_Z_ORDER_TOP      eCavinciZorder_Top
#define     CCIF_Z_ORDER_AFTER    eCavinciZorder_AfterWindow

typedef LONG CCIFRET;
typedef LONG CCIF_LONG;
typedef ULONG CCIF_ULONG;
typedef UBYTE CCIF_UBYTE;

extern LONG caVinci_ForceUpdateFullScreen(CC_WINDOW_MANAGER_CLIENT_ID clientID);

#ifdef __cplusplus
};
#endif

#endif /* __cavinci_h__ */

