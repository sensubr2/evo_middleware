/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: Xlog.h $
 * $brcm_Revision: M3_NDS_HDI4/2 $
 * $brcm_Date: 6/16/09 9:14a $
 *
 * Module Description: This file was obtained from NDS.
 * 
 *   Copyright (C) 2003  : NDS Ltd.
 *
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 *
 * ===========================================================================
 * 	This file is the communication send module header.
 *
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/xremotemsg/Xlog.h $
 * 
 * M3_NDS_HDI4/2   6/16/09 9:14a agadre
 * CSP237016: Update the NDS server side components to the latest version
 * M.
 *
 *
 ***************************************************************************/

/**************************************************************/
/* Error log definitions */
/**************************************************************/

#ifndef XLOG_H_
#define XLOG_H_

/**************************************************************/
/*                              INCLUDES                                                                      */
/**************************************************************/

/* system include files */
#include <stdio.h>
/* #include "opentvx.h" */

/* application include files */


#ifdef __cplusplus
extern "C" {
#endif

/**************************************************************/
/*                GLOBAL DEFINITIONS                                                             */
/**************************************************************/

/**************************************************************/

/* default log msg prefix - if not defined otherwise */
#ifndef XLOG_DEFAULT_MSG_PREFIX
#define XLOG_DEFAULT_MSG_PREFIX		""
#endif

void Xlog_Print( const char *format, ...);
/* macro to log a message with the default prefix, and with the specified level, group - used below */
#define XLOG_MSG     Xlog_Print ("\nNDS: " XLOG_DEFAULT_MSG_PREFIX " : "), Xlog_Print
#define XLOG_ERRMSG  Xlog_Print ("\nNDS: ERROR : " XLOG_DEFAULT_MSG_PREFIX " : "), Xlog_Print


/* macro to check and log a command expression - e.g if (XLOG_ERR(status != ok)) */
#define XLOG_ERR(cmd)				((cmd) ? (XLOG_ERRMSG( #cmd ), 1) : 0)

#ifdef __cplusplus
}
#endif

#endif /* XLOG_H_ */
