/***************************************************************************
 *     Copyright (c) 2003, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile:$
 * $brcm_Revision:$
 * $brcm_Date:$
 *
 * Module Description: This file contains Broadcom NDS ICAM client
 *                     test application menus.                     
 *
 * Revision History:
 *
 * $brcm_Log:$
 *
 *
 ***************************************************************************/
#ifndef NSK2_CLI_MAIN_H__
#define NSK2_CLI_MAIN_H__

int NSK2_CLI_TopMenu(
		void *data
);



int NSK2_CLI_main(
		void *data
);

#if 0
void BICM_CLI_StartXConnection(
	#if (NEXUS_HAS_ICAM==1)
		
		NEXUS_IcamOpenXConnection_req_t *openXConnectionreq
	#else
       BICM_OpenXConnection_req_t *openXConnectionreq
	#endif
);
#endif
#endif /* NSk2_CLI_MAIN_H__ */
