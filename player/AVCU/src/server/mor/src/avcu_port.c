/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "avcu_port.h"
#include "avcu_api.h"
#include "x37_common.h"


/**	@brief Convert AVCU status code to FLM status code.
 *	@retval #appropriate FLM status code, to the given AVCU status code  */
XSTATUS AVCU_PORT_ConvertStatus2FLM(SYSTEM_STATUS avcu_status)
{
	XSTATUS ret_stat = XSTATUS_IP_ERR_UNSPECIFIED;

	switch (avcu_status)
	{
		case AVCU_API_STATUS_INVALID_URL:
			ret_stat = XSTATUS_IP_ERR_INVALID_URL;
		break;
			
		case AVCU_API_STATUS_OBJECT_REDIRECTED:
			ret_stat = XSTATUS_IP_ERR_OBJECT_REDIRECTED;
		break;

		case AVCU_API_STATUS_ACCESS_FORBIDDEN:
			ret_stat = XSTATUS_IP_ERR_ACCESS_FORBIDDEN;
		break;
		
		case AVCU_API_STATUS_CONTENT_NOT_FOUND:
			ret_stat = XSTATUS_IP_ERR_CONTENT_NOT_FOUND;
		break;
		
		case AVCU_API_STATUS_CONTENT_GONE:
			ret_stat = XSTATUS_IP_ERR_CONTENT_GONE;
		break;
		
		case AVCU_API_STATUS_SERVER_ERROR:
			ret_stat = XSTATUS_IP_ERR_SERVER_ERROR;
		break;
		
		case AVCU_API_STATUS_IP_NETWORK_DOWN:
			ret_stat = XSTATUS_IP_ERR_IP_NETWORK_DOWN;
		break;
		
		case AVCU_API_STATUS_CONNECTION_ERROR:
			ret_stat = XSTATUS_IP_ERR_CONNECTION_ERROR;
		break;
		
		case AVCU_API_STATUS_NAME_LOOKUP_FAILED:
			ret_stat = XSTATUS_IP_ERR_NAME_LOOKUP_FAILED;
		break;

		default:
			/* ret_stat has been initiated with XSTATUS_IP_ERR_UNSPECIFIED */
		break;
	}

	return ret_stat;
}

/**	@brief Convert FLM status code to system status code.
 *	@retval #appropriate system status code, to the given FLM status code  */
SYSTEM_STATUS AVCU_PORT_ConvertStatus2AVCU(XSTATUS flm_status)
{
	SYSTEM_STATUS ret_stat = AVCU_API_STATUS_IO_ERROR;
	
	switch (flm_status)
	{
		case XSTATUS_IP_ERR_INVALID_URL:
			ret_stat = AVCU_API_STATUS_INVALID_URL;
		break;
		
		case XSTATUS_IP_ERR_OBJECT_REDIRECTED:
			ret_stat = AVCU_API_STATUS_OBJECT_REDIRECTED;
		break;

		case XSTATUS_IP_ERR_INTERNAL:
			ret_stat = AVCU_API_STATUS_IO_ERROR;
		break;
		
		case XSTATUS_IP_ERR_REQUEST_OUT_OF_RANGE:
			ret_stat = AVCU_API_STATUS_IO_ERROR;
		break;
		
		case XSTATUS_IP_ERR_BAD_REQUEST:
			ret_stat = AVCU_API_STATUS_IO_ERROR;
		break;
		
		case XSTATUS_IP_ERR_ACCESS_FORBIDDEN:
			ret_stat = AVCU_API_STATUS_ACCESS_FORBIDDEN;
		break;
		
		case XSTATUS_IP_ERR_CONTENT_NOT_FOUND:
			ret_stat = AVCU_API_STATUS_CONTENT_NOT_FOUND;
		break;
		
		case XSTATUS_IP_ERR_CONTENT_GONE:
			ret_stat = AVCU_API_STATUS_CONTENT_GONE;
		break;
		
		case XSTATUS_IP_ERR_SERVER_ERROR:
			ret_stat = AVCU_API_STATUS_SERVER_ERROR;
		break;
		
		case XSTATUS_IP_ERR_IP_NETWORK_DOWN:
			ret_stat = AVCU_API_STATUS_IP_NETWORK_DOWN;
		break;
		
		case XSTATUS_IP_ERR_CONNECTION_ERROR:
			ret_stat = AVCU_API_STATUS_CONNECTION_ERROR;
		break;
		
		case XSTATUS_IP_ERR_NAME_LOOKUP_FAILED:
			ret_stat = AVCU_API_STATUS_NAME_LOOKUP_FAILED;
		break;

		case XSTATUS_IP_ERR_UNSPECIFIED:
			ret_stat = AVCU_API_STATUS_IO_ERROR;
		break;

		default:
			/* ret_stat has been initiated with AVCU_API_STATUS_IO_ERROR */
		break;
	}

	return ret_stat;
}


