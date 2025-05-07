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
*  $Revision:   1.0  $$Author:   THOMASN  $$Date:   Jun 05 2006 16:56:16  $
*
******************************************************************************/

#ifndef davinci_h_inc_
#define davinci_h_inc_

#include "davinciAPI.h"

#define CCIF_CANVAS_DRIVER "OSD2"

typedef enum
{
    eDavinciZorder_AfterWindow,
    eDavinciZorder_Top,
    eDavinciZorder_Bottom
} DavinciZorder;

    
typedef WINDOW_MANAGER_CLIENT_ID CCIF_CLIENT_HANDLE;
typedef hDavinciWindow CCIF_WINDOW_HANDLE;
typedef hDavinciCanvas CCIF_CANVAS_HANDLE;
typedef DavinciZorder CCIF_Z_ORDER_HANDLE;

#define     ERR_CCIF_OK         ERR_DAVINCI_OK
#define     ERR_CCIF_FAILED     ERR_DAVINCI_FAILED

#define     CCIF_Z_ORDER_BOTTOM   eDavinciZorder_Bottom
#define     CCIF_Z_ORDER_TOP      eDavinciZorder_Top
#define     CCIF_Z_ORDER_AFTER    eDavinciZorder_AfterWindow

typedef int32_t CCIFRET;
typedef int32_t CCIF_LONG;
typedef uint32_t CCIF_ULONG;
typedef uint8_t CCIF_UBYTE;

#endif


