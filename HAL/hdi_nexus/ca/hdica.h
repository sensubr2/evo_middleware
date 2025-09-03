/***************************************************************************
 *     Copyright (c) 2003-2007, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdica.h $
 * $brcm_Revision: minlin_97454_NDS_HDI4/1 $
 * $brcm_Date: 9/21/07 11:16a $
 *
 * Module Description: This file contains Broadcom NDS ICAM client
 *                     OS independent APIs and data structures. 
 *                    			                    
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/ca/hdica.h $
 * 
 * minlin_97454_NDS_HDI4/1   9/21/07 11:16a minlin
 * CSP112315: HD ICAM CA source
 * 
 *
 ***************************************************************************/
#ifndef HDICA_H__
#define HDICA_H__

#include "cahdiver.h"

NDS_STATUS CAICAM_CloseXConnection(
      NDS_ULONG x_connection
);

NDS_STATUS CAICAM_OpenXConnection(
      NDS_ULONG x_connection
);

#endif
