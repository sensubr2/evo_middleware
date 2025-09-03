/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: Priorities.h $
 * $brcm_Revision: M3_NDS_HDI4/2 $
 * $brcm_Date: 6/16/09 9:06a $
 *
 * Module Description: This file was obtained from NDS.
 * 
 *
 *  Copyright (c) 2002  : NDS - News Digital Systems
 *  
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *  
 *  The copyright of this document is vested in News Digital Systems Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *  
 *  Project Name        : XTV Harmonizer
 *  Task/Module Name    : 
 *  File Name           : Priorities.h
 *  Author              : Shlomi Waksman
 *  Originated          : 10/13/02
 *  
 *  Description         : 
 *                      : 
 *                      : 
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/xremotemsg/Priorities.h $
 * 
 * M3_NDS_HDI4/2   6/16/09 9:06a agadre
 * CSP237016: Update the NDS server side components to the latest version
 * M.
 *
 *
 ***************************************************************************/

#include "XtvTypes.h"

/******************** GLOBAL FUNCTIONS ****************************************/

#ifdef UCOS  /* ucos doesn't allow having two tasks with the same priority */

#define XTVHARMONIZER_PRIORITY_0	X_NDS_OS_PRIORITY_70 /* (96)  Receive				*/
#define XTVHARMONIZER_PRIORITY_1	X_NDS_OS_PRIORITY_71 /* (97)  Send					*/
#define XTVHARMONIZER_PRIORITY_2	X_NDS_OS_PRIORITY_72 /* (98)  Message parser		*/
#define XTVHARMONIZER_PRIORITY_3	X_NDS_OS_PRIORITY_73 /* (99)  RASP Stop				*/
#define XTVHARMONIZER_PRIORITY_4	X_NDS_OS_PRIORITY_74 /* (100) File transfer			*/
#define XTVHARMONIZER_PRIORITY_5	X_NDS_OS_PRIORITY_75 /* (101) Task 1				*/
#define XTVHARMONIZER_PRIORITY_6	102					 /* (102) Task 2				*/
#define XTVHARMONIZER_PRIORITY_7	103					 /* (103) Task 3				*/
#define XTVHARMONIZER_PRIORITY_8	104					 /* (104) Main Record Task		*/
#define XTVHARMONIZER_PRIORITY_9	105					 /* (105) Second Record Task	*/
#define XTVHARMONIZER_PRIORITY_10	106					 /* (106) Play task				*/
#define XTVHARMONIZER_PRIORITY_11	107					 /* (107) Cut task				*/

#else

#define XTVHARMONIZER_PRIORITY_0	X_NDS_OS_PRIORITY_70 /* Receive						*/
#define XTVHARMONIZER_PRIORITY_1	X_NDS_OS_PRIORITY_70 /* Send						*/
#define XTVHARMONIZER_PRIORITY_2	X_NDS_OS_PRIORITY_70 /* Message parser				*/
#define XTVHARMONIZER_PRIORITY_3	X_NDS_OS_PRIORITY_70 /* RASP Stop					*/
#define XTVHARMONIZER_PRIORITY_4	X_NDS_OS_PRIORITY_70 /* File transfer				*/
#define XTVHARMONIZER_PRIORITY_5	X_NDS_OS_PRIORITY_70 /* Task 1						*/
#define XTVHARMONIZER_PRIORITY_6	X_NDS_OS_PRIORITY_70 /* Task 2						*/
#define XTVHARMONIZER_PRIORITY_7	X_NDS_OS_PRIORITY_70 /* Task 3						*/
#define XTVHARMONIZER_PRIORITY_8	X_NDS_OS_PRIORITY_70 /* Main Record Task			*/
#define XTVHARMONIZER_PRIORITY_9	X_NDS_OS_PRIORITY_70 /* Second Record Task			*/
#define XTVHARMONIZER_PRIORITY_10	X_NDS_OS_PRIORITY_70 /* Play task					*/
#define XTVHARMONIZER_PRIORITY_11	X_NDS_OS_PRIORITY_70 /* Cut task					*/

#endif
