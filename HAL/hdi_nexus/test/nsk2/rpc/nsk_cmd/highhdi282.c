/*============================================================================
=  Copyright (c) 1995 - 2005 : NDS Limited
=
=  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.  
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied. 
==============================================================================
=
=  Project Name 		:	NSK2 
=  Task/Module Name		:	NSK2 282 glue
=  File Name			:	282_glue.c
=  Author				:	Zvika Naparstek
=  Creation Date		:	December 2009
=
=  Description			:	This file contains the 282 glue for NSK2 
=
============================================================================*/
#include <stdio.h>

#include "ndstypes.h"
#include "nsk2hdi.h"
#include "nskmapi.h" 
#include "nsk2ldi.h"
#include "highhdi282.h"

X_CONNECTION xConnection[MAX_XCONNECTIONS];


/***************************************************************************
* Function name		: HDX_SetCaValue
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned long x_connection
* Argument			: unsigned char ca_value
***************************************************************************/
unsigned short HDX_SetCaValue(unsigned long x_connection, unsigned char ca_value)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_DefineDescramblerType
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned long x_connection
* Argument			: unsigned char descrambler_type
***************************************************************************/
unsigned short HDX_DefineDescramblerType(unsigned long x_connection, unsigned char descrambler_type)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_StopDescrambler
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned long x_connection
* Argument			: unsigned short stream_pid
***************************************************************************/
unsigned short HDX_StopDescrambler(unsigned long x_connection, unsigned short stream_pid)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_ExtendedSetDescrambler
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned long x_connection
* Argument			: unsigned short stream_pid
* Argument			: int descrambling_key_length
* Argument			: unsigned char *descrambling_key_descrip
* Argument			: NDS_ODDEVEN key
***************************************************************************/
unsigned short HDX_ExtendedSetDescrambler(unsigned long x_connection, unsigned short stream_pid, int descrambling_key_length, unsigned char *descrambling_key_descrip, int key)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_GetResponseToChallenge
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned char * nonce
* Argument			: unsigned char nonce_length
* Argument			: int descrambling_key_length
* Argument			: unsigned char *descrambling_key_descrip
* Argument			: unsigned char * response
* Argument			: unsigned char * response_length
***************************************************************************/
unsigned short HDX_GetResponseToChallenge(unsigned char *nonce, unsigned char nonce_length, int descrambling_key_length, unsigned char *descrambling_key_descrip, unsigned char *response , unsigned char *response_length)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_EncryptData
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned int input_data_len
* Argument			: const unsigned char *input_data
* Argument			: unsigned int output_buffer_len
* Argument			: unsigned int *actual_output_len
* Argument			: unsigned char *output_buffer
***************************************************************************/
unsigned short HDX_EncryptData(unsigned int input_data_len, const unsigned char *input_data, unsigned int output_buffer_len, unsigned int *actual_output_len, unsigned char *output_buffer)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_SecondaryScramblingKey
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned long x_connection
* Argument			: unsigned char operation
* Argument			: unsigned char *key_ptr
***************************************************************************/
unsigned short HDX_SecondaryScramblingKey(unsigned long x_connection, unsigned char operation, unsigned char *key_ptr)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_GetSerializationInfo 
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned int info_type
* Argument			: unsigned int serialization_data_len
* Argument			: unsigned int *actual_serialization_data_len
* Argument			: unsigned char *serialization_data
***************************************************************************/
unsigned short HDX_GetSerializationInfo (unsigned int info_type, unsigned int serialization_data_len, unsigned int *actual_serialization_data_len, unsigned char *serialization_data)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_GetNumHwModules
* Description	    : 
* Return type		: unsigned int 
* Argument			: unsigned int *num_hw_modules
* Argument			: unsigned int *hw_configuration_id
***************************************************************************/
unsigned int HDX_GetNumHwModules(unsigned int *num_hw_modules, unsigned int *hw_configuration_id)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_GetHwModuleId
* Description	    : 
* Return type		: unsigned int 
* Argument			: unsigned int module_index
* Argument			: unsigned int hw_configuration_id
* Argument			: unsigned int *hw_module_id
***************************************************************************/
unsigned int HDX_GetHwModuleId(unsigned int module_index, unsigned int hw_configuration_id, unsigned int *hw_module_id)
{
	return NSKM_STATUS_OK;
}


/***************************************************************************
* Function name		: HDX_GetHwModuleProperties
* Description	    : 
* Return type		: unsigned int 
* Argument			: unsigned int hw_module_id
* Argument			: unsigned int property_id
* Argument			: unsigned int prop_buffer_length
* Argument			: unsigned int  *actual_prop_length
* Argument			: unsigned char *property_buffer
***************************************************************************/
unsigned int HDX_GetHwModuleProperties(unsigned int hw_module_id, unsigned int property_id, unsigned int prop_buffer_length, unsigned int  *actual_prop_length, unsigned char *property_buffer)
{
	return NSKM_STATUS_OK;
}
