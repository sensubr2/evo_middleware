/****************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             					*
*                                                                             								*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				*
* without whose prior written permission its contents must not be published,  				*
* adapted or reproduced in any form or disclosed or issued to any third party.			*
*****************************************************************************
*                                                                             								*
*  Project Name             :  AppEngine                                           						*
*  Task/Module Name    :  Progressive Playback (PDL) Module		                  			*
*  File Name                  :  ppcparams.c								      			*
*  Author                      :  Kirti                                 								*
*  Originated                 :                                              								*
*                                                                             								*
*  Description               :  Interface Dealing with Progressive Playback Params			*
*                      :                                                      								*
*                                                                             								*
*****************************************************************************
*                                                                             								*
*  Last Modification  (Ref. PVCS for Modification History)                    					*
*  -------------------------------------------------------                    		*
*  $Revision:   1.6  $$Author:   ramarajb  $$Date:   12 Oct 2006 18:07:36  $  			*
*                                                                             								*
*****************************************************************************/

#include "type.h"

/* Entire file should be under feature diversity for feature - PDL */
#ifdef FEATURE_IP_PDL
#include "string.h"
#include "apitype.h"
#include "device.h"
#include "apirtc.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xtvtypes.h"

#include "apisienq.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apiprov.h"
#include "apigui.h"
#include "appmgr.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "parental.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "data2ird.h"
#include "ppcparams.h"
#include "applog.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
	#define EPGE_DBG(params)  EPGE_PPCPARAMS_DBG(params)
#else
	#define EPGE_DBG(params)

#endif

static ULONG  PPCArrToInt32( UBYTE *pBytes )
{
	return (ULONG)(*(pBytes) << 24 | *(pBytes + 1) << 16 | *(pBytes + 2) << 8 | *(pBytes + 3));
}

STATUS
	PPCPARAMS_UpdatePPCParams(PPC_DATA_TO_EPG* raw_data_to_epg_pl)
{
	STATUS status = ERROR;

	NVRAM_PPCCONFIG_PARAMS nvram_ppc = {0};
	SHORT ppc_set = PPC_PARAMS_SET_ONE;
	UBYTE *data = raw_data_to_epg_pl->params_data;
	NVRAM_PPCCONFIG_PARAMS ppc_params_from_nvram = {0};
	SHORT payload_index = 0;
	USHORT dbg_index = 0;

	/* copied the tag */
	nvram_ppc.ppc_target_set = data[payload_index];

	if(nvram_ppc.ppc_target_set == PPC_TARGET_SET1)
	{
		ppc_set = PPC_PARAMS_SET_ONE;
	}
	if (nvram_ppc.ppc_target_set == PPC_TARGET_SET2)
	{
		ppc_set  = PPC_PARAMS_SET_TWO;
	}

	payload_index += 1;
	nvram_ppc.ppc_params[ppc_set].min_resident_duration = PPCArrToInt32(&data[payload_index]); /* Tr in ULONG */

	payload_index += PPC_DURATION_SIZE;
	nvram_ppc.ppc_params[ppc_set].min_future_duration = PPCArrToInt32(&data[payload_index]); /* Tf in ULONG */

	payload_index += PPC_DURATION_SIZE;
	nvram_ppc.ppc_params[ppc_set].min_download_duration = PPCArrToInt32(&data[payload_index]); /* T0 in ULONG */

	/* if the Target is PPC_TARGET_SAME_SETS i.e. 0xFF. Received Set will be first and same values from Set1 will be copied in Set2*/
	if (nvram_ppc.ppc_target_set == PPC_TARGET_SAME_SETS)
	{
		nvram_ppc.ppc_params[PPC_PARAMS_SET_TWO].min_resident_duration = nvram_ppc.ppc_params[PPC_PARAMS_SET_ONE].min_resident_duration;

		nvram_ppc.ppc_params[PPC_PARAMS_SET_TWO].min_future_duration = nvram_ppc.ppc_params[PPC_PARAMS_SET_ONE].min_future_duration;

		nvram_ppc.ppc_params[PPC_PARAMS_SET_TWO].min_download_duration = nvram_ppc.ppc_params[PPC_PARAMS_SET_ONE].min_download_duration;
	}

	/* if the Target is PPC_TARGET_DIFF_SETS i.e. 0x11. Then we will receive both the sets and below code will parse the set2 in NVRAM Structure. */
	if (nvram_ppc.ppc_target_set == PPC_TARGET_DIFF_SETS)
	{
		payload_index += PPC_DURATION_SIZE;
		nvram_ppc.ppc_params[PPC_PARAMS_SET_TWO].min_resident_duration = PPCArrToInt32(&data[payload_index]);

		payload_index += PPC_DURATION_SIZE;
 		nvram_ppc.ppc_params[PPC_PARAMS_SET_TWO].min_future_duration = PPCArrToInt32(&data[payload_index]);

		payload_index += PPC_DURATION_SIZE;
 		nvram_ppc.ppc_params[PPC_PARAMS_SET_TWO].min_download_duration = PPCArrToInt32(&data[payload_index]);
	}

	/* Get PPC data from NVRAM */
 	status = STORAGE_GetPPCConfigParams(&ppc_params_from_nvram);

	EPGE_DBG(("PPCPARAMS_UpdatePPCParams, Got from NVRAM: target set = %d", ppc_params_from_nvram.ppc_target_set));
	for(dbg_index = 0; dbg_index < NVRAM_PPC_TARGET_SET; dbg_index++)
	{
		EPGE_DBG(("Set %d: resident duration = %ld, future duration = %ld, download duration = %ld", (dbg_index+1), \
						ppc_params_from_nvram.ppc_params[dbg_index].min_resident_duration, 	\
						ppc_params_from_nvram.ppc_params[dbg_index].min_future_duration, 	\
						ppc_params_from_nvram.ppc_params[dbg_index].min_download_duration));
	}

	if ((status != OK) || (memcmp(&(ppc_params_from_nvram.ppc_params), &(nvram_ppc.ppc_params), sizeof(nvram_ppc.ppc_params)) != 0))
	{
		EPGE_DBG(("PPCPARAMS_UpdatePPCParams, Putting to NVRAM: target set = %d", nvram_ppc.ppc_target_set));

		for(dbg_index = 0; dbg_index < NVRAM_PPC_TARGET_SET; dbg_index++)
		{
			EPGE_DBG(("Set %d: resident duration = %ld, future duration = %ld, download duration = %ld", (dbg_index+1), \
							nvram_ppc.ppc_params[dbg_index].min_resident_duration, 	\
							nvram_ppc.ppc_params[dbg_index].min_future_duration, 	\
							nvram_ppc.ppc_params[dbg_index].min_download_duration));
		}

		status = STORAGE_PutPPCConfigParams(&nvram_ppc);
	}
	else
	{
		EPGE_DBG(("PPCPARAMS_UpdatePPCParams Not Updating NVRAM: Get status is ERROR OR values are same. \
				  Status = %d", status));
	}

	return status;
}

/******************************************************************************
 *
 *  Function Name : Handle Raw Data Message
 *  Description   : Store the Raw Data message inside NVRAM with appropriate payload details
 *
 *  Parameters    :  .
 *
 *  Returns       : STATUS OK.
 *
 *
 ******************************************************************************/
STATUS
    PPCParams_HandlerRawDataMessage(void* payload)
    {
		STATUS 			status = ERROR;
		PPC_DATA_TO_EPG* raw_data_to_epg_pl = (PPC_DATA_TO_EPG*)payload ;

		EPGE_DBG(("PPCParams_HandlerRawDataMessage: payload address = 0x%x", payload));

		if (raw_data_to_epg_pl != NULL)
		{
	    		status = PPCPARAMS_UpdatePPCParams(raw_data_to_epg_pl);
		}

		return status;
    }

#endif /* FEATURE_IP_PDL */

