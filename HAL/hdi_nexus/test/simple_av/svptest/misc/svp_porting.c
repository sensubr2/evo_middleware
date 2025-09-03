/***************************************************************************
 *     Copyright (c) 2003-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: svp_porting.c $
 * $brcm_Revision: M3_NDS_HDI4/4 $
 * $brcm_Date: 7/16/09 3:09p $
 *
 * Module Description: 	This file contains Broadcom NDS ICAM client
 *                     	porting interface. In this case we will assume that
 *						NEXUS is present.
 *						
 *                    			                    
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/misc/svp_porting.c $
 * 
 * M3_NDS_HDI4/4   7/16/09 3:09p agadre
 * CSP243683: Moved the SVP hardware initialization into the SVP module
 * initialization. So it is no longer needed here. Also removed the
 * BHSM_TEST_Debug_RD_WR_NSKReset function as it was a legacy function
 * that is no longer needed.
 * 
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/1   5/28/09 5:27p cnovak
 * CSP232818: Use BSPCFG_HeapIdSecure when opening Nexus SVP.
 * 
 * M3_NDS_HDI4/2   4/16/09 2:05p agadre
 * CSP224502: Pass in secure heap handle to SVP.
 * 
 * M3_NDS_HDI4/1   4/10/09 9:06a agadre
 * CSP208604: Added first version of misc. files for SVP testing.
 * 
 *
 ***************************************************************************/
/* NDS includes */
#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"

/* BRCM includes */
#include "blst_list.h"
#include "bspcfg.h"

/* NEXUS includes */
#include "nexus_icam.h"
#include "nexus_svp.h"
#include "nexus_pid_channel.h"
#include "icam_porting.h"
#include "nexus_platform.h"


#include "bhsm_debug_rdwr.h"

#include "bkni_ucos.h"
#include "hdisys.h"

BDBG_MODULE(icam_porting);

STATISTICS gStatistics;

static void *Svp_SERVER_Wait_sem;


NDS_STATUS SvpTestPorting_Init()
{
	BERR_Code errCode = BERR_SUCCESS;
	NDS_STATUS	retCode;

	retCode = CA_OK;

	BKNI_Memset(&gStatistics, 0x00, sizeof(gStatistics));

	if (errCode == BERR_SUCCESS)
	{
    	/* use a semaphore to put it to sleep. */
    	X_NDS_OS_CreateSemaphore (&Svp_SERVER_Wait_sem, 0);

    	/* This will release the semaphore so work can begin */
    	if (X_NDS_OS_ReleaseSemaphore(Svp_SERVER_Wait_sem) != OK )
		{
			BDBG_ERR(("SvpTestPorting_Init 1 : Error requesting Svp_SERVER_Wait_sem = %p.\n", 
				Svp_SERVER_Wait_sem));
		}
		else
		{
			BDBG_ERR(("SvpTestPorting_Init 1 : Success requesting Svp_SERVER_Wait_sem = %p.\n", 
				Svp_SERVER_Wait_sem));

		}

    	/* Init RPC for NDS */
    	XRemoteMsg_Init(1);
    	XRPC_Init(); 
    	XRPC_MODULES_Init();


    	/* This will try to grab the semaphore and fall through */
    	if (X_NDS_OS_RequestSemaphore(Svp_SERVER_Wait_sem) != OK )
		{
			BDBG_ERR(("SvpTestPorting_Init 2 : Error requested Svp_SERVER_Wait_sem = %p.\n", 
				Svp_SERVER_Wait_sem));
		}

    	/* This will try to grab the semaphore that is not available
        putting this task to sleep. */
    	if (X_NDS_OS_RequestSemaphore(Svp_SERVER_Wait_sem) != OK )
		{
			BDBG_ERR(("SvpTestPorting_Init 2 : Error requested Svp_SERVER_Wait_sem = %p.\n", 
				Svp_SERVER_Wait_sem));
		}
	}
	else
	{
		XRPC_MODULES_Shut();
		XRPC_Shut();
		XRemoteMsg_Shut();	
	}
	return retCode;
}


void SvpTestPorting_ChipReset(void)
{
 	HDIResetSTB();
    return;
}


