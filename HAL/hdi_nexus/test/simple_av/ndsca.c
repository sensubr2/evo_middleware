/****************************************************************************
 *     Copyright (c) 1998-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: ndsca.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1 $
 * $brcm_Date: 3/3/09 5:27p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/ndsca.c $
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   3/3/09 5:27p cnovak
 * CSP214661: Set the returned pointers to NULL so we don't get data
 * corruption.
 * 
 * cnovak_97454_NDS_HDI4/3   9/27/07 6:57p cnovak
 * CSP115844: Fix return value.
 * 
 * cnovak_97454_NDS_HDI4/2   9/27/07 5:55p cnovak
 * CSP115844: Remove global test variables.
 * 
 * cnovak_97454_NDS_HDI4/1   9/27/07 3:15p cnovak
 * CSP115844:
 * 
 ***************************************************************************/

#include "ucos.h"
#include "type.h"
#include "hditype.h"

#include "cahdiver.h"

#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"

BDBG_MODULE(ndsca);

/****************************************************************************
****************************************************************************/
NDS_STATUS 
XCORECA_EmmReceived(NDS_ULONG x_connection, XEMM_MSG *emm_msg)
{
    emm_msg = NULL;
    
	return OK;
}

NDS_STATUS 
XCORECA_EcmReceived(NDS_ULONG x_connection,
					XECM_MSG *ecm_msg,
					NDS_ULONG hi_counter,
					NDS_ULONG lo_counter)
{
    ecm_msg = NULL;
    
	return OK;
}

NDS_STATUS 
XCORECA_CbModuleType(int num_of_modules, CA_MODULE_TYPE *ca_module_type)
{
    ca_module_type = NULL;
    
	return OK;
}

NDS_STATUS 
CORECA_SmartCardComm (NDS_BYTE smart_card_comm_msg)
{
	return OK;
}


