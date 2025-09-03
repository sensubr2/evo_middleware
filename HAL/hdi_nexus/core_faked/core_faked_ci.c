/****************************************************************************
 *     Copyright (c) 2008, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: core_faked_ci.c $
 * $brcm_Revision: cnovak_97454_NDS_HDI4/1 $
 * $brcm_Date: 1/31/08 5:28p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/core_faked/core_faked_ci.c $
 * 
 * cnovak_97454_NDS_HDI4/1   1/31/08 5:28p cnovak
 * CSP140995: CORE stubs for DVB-CI support
 * 
 ***************************************************************************/

#include <ucos.h>

#include "type.h"
#include "hditype.h"

#include "bstd.h"
#include "bkni.h"

#include "hdicicam.h"


/****************************************************************************
****************************************************************************/
HDI_STATUS 
CORECiSlotCapabilites(USHORT slot_id, 
					  UBYTE num_of_tuner_devices, 
					  DEVICE_NO* array_of_tuner_numbers)
{
	
	return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
CORECiInsertModule (USHORT slot_id)
{
	HDI_STATUS status = OK;
	/* Notification of a valid DVB-CI module. Route the slot so we can
	   use it
	*/

	status = HDICiRouteSlot(0, slot_id);
	if (status != OK) {
		BKNI_Printf("Failed to route DVB-CI slot %d\n", slot_id);
	}

	return status;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
CORECiExtractModule (USHORT slot_id)
{
	HDI_STATUS status = OK;

	status = HDICiUnRouteSlot(slot_id);
	if (status != OK) {
		BKNI_Printf("Failed to unroute DVB-CI slot %d\n", slot_id);
	}

	return status;
}



