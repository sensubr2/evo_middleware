/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd log
 * This file API definations related to log for pppd server and pppd client.
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author
 * @version
 * @date
 */

#include <string.h>
#include <ssm_api_componentrecord.h>
#include <pppd_messages.h>
#include <pppd_log.h>
#include <diag.h>
#include <diag_log.h>
#include <sysinit_api.h>
#include <systemconfig.h>
#include <systemconfig_common.h>
#include <memman_api.h>
/******************************************************************************************/
/**  @brief PPPD_client_diaglog_init function
  *
  *  This function does the initialialisation of Diag component on client side
  *
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_client_diaglog_init(void)
{
	/* Initialisation of the Log system DIAG */
	SYSTEM_STATUS lret;
	lret = DIAG_LOG_Init();
	if(lret == DIAG_LOG_STATUS_SUCCESS)
	{
		PPPD_PRINT_INFO("DIAG_LOG_Init success \n");
		lret = DIAG_LOG_RegisterTraceSegment((char *)PPPD_CLIENT_NAME,
				(uint32_t)strlen(PPPD_CLIENT_NAME),
				(DIAG_CMN_tRPCTable_t *)NULL,
				&PPPD_DiagLogID);
		if(lret == DIAG_LOG_STATUS_SUCCESS) 
		{
			PPPD_PRINT_INFO("DIAG_LOG_RegisterTraceSegment succes..\n");

			lret = DIAG_LOG_SetTraceSettings(PPPD_DiagLogID, PPPD_LOG_ALL);
			if(lret == DIAG_LOG_STATUS_SUCCESS) 
			{
				PPPD_PRINT_INFO("DIAG_LOG_SetTraceSettings success \n");
				return PPPD_STATUS_OK;
			}
			PPPD_PRINT_ERROR("DIAG_LOG_SetTraceSettings failed \n");
			lret = DIAG_LOG_UnregisterTraceSegment(PPPD_DiagLogID);
			if(lret != DIAG_LOG_STATUS_SUCCESS) 
			{
				PPPD_PRINT_ERROR("DIAG_LOG_UnregisterTraceSegment failed \n");
			}
		}
		if(DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS) 
		{
			PPPD_PRINT_ERROR("DIAG_LOG_Term failed \n");
		}
		else 
		{
			PPPD_PRINT_INFO("DIAG_LOG_Term success \n");
		}
		return PPPD_STATUS_FAILURE;
	}
	PPPD_PRINT_ERROR("DIAG_LOG_Init failed \n");
	return PPPD_STATUS_FAILURE;
}

/******************************************************************************************/
/**  @brief PPPD_client_diaglog_term function
  *
  *  This function does the termination of Diag component on client side
  *
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_client_diaglog_term(void)
{
	SYSTEM_STATUS lret;

	PPPD_LOG_FN_ENTRY(( __FUNCTION__));

	lret = DIAG_LOG_UnregisterTraceSegment(PPPD_DiagLogID);
	if(lret != DIAG_LOG_STATUS_SUCCESS) 
	{
		PPPD_PRINT_ERROR("DIAG_LOG_UnregisterTraceSegment failed \n");
	}
	else 
	{
		PPPD_PRINT_INFO("DIAG_LOG_UnregisterTraceSegment success \n");
	}

	if(DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS) 
	{
		PPPD_PRINT_ERROR("DIAG_LOG_Term failed \n");
	}
	else 
	{
		PPPD_PRINT_INFO("DIAG_LOG_Term success \n");
	}

	return PPPD_STATUS_OK;
}


