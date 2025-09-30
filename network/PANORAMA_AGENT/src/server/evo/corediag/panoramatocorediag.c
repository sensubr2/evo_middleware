/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


#include "stdio.h"
#include "malloc.h"
#include "string.h"

#include "panmw.h"
#include "pan_main.h" //for status only
#include "dcf.h"

#include "corediag_params_api.h"

#include "corediag_panorama_api.h"
#include "corediag_client.h"
#include "corediag_internal.h"
#include "corediag_debug.h"

#include "corediag_interfaces.h"


#define NUM_INSTANCES 1


 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_GetParam
 *  Description   : This is the wrapper function that performs the Get operation
                    for Panorama Agent. This calls the CoreDiag Get API 
 *  Parameters    : reqH - the request handle for the request
                    param - the parameter whose value is to be obtained
                    indexed_instance_list - the array of instances of the parameter

 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_FAILED_TO_RETRIVE_DATA
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/
PANMW_STAT PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{

    PANMW_STAT status = PANMW_STAT_OK;
    COREDIAG_API_STATUS COREDIAG_status = COREDIAG_API_STATUS_OK;

	//code was: COREDIAG_API_PARAM_GetParam_Value(reqH,param,(int32_t*)iVec,NUM_INSTANCES);
    COREDIAG_status = COREDIAG_PARAM_GetParam_Value(reqH,param, iVec);
	
    status = MapCoreDiagToPanReturn(COREDIAG_status);
    return status;
}

COREDIAG_API_STATUS COREDIAG_PARAM_GetParam_Value(
                                COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec)
{    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_PARAM_NODE *node = NULL;
    char string_value[PARAM_MAX_LENGTH]={'\0'};
    COREDIAG_API_ABSTRACT_DATA_STORAGE data_value;
    
	PANOS_DECLARE_FUNCTION("COREDIAG_PARAM_GetParam_Value");

    COREDIAG_FUNCTION_ENTRY("COREDIAG_PARAM_GetParam_Value");
    do
    {
        /*Check if the parameter has been registered*/
        node = COREDIAG_PARAM_FindParamFromRegisteredList( 
                                    COREDIAG_LIST_TYPES_GET_PARAM_LIST, 
                                    param );
        
        if (( node == NULL) || (node->client_info->is_client_valid == false))
        {
            status = COREDIAG_API_STATUS_GET_PARAM_PARAM_NOT_AVAILABLE;
            COREDIAG_MESSAGE_ERROR("Parameter not available ");
            break;
        }

        data_value.string = string_value;
		PANOS_LOG_INFO("[COREDIAG_API][CD->MW] GPV started... param=%s",DCF_GetParamName(param));
        status = ( *node->client_info->handler_list.GetParameterCB)
                                (request_handle,param,iVec,
                                 &data_value);
                                 
        if (status == COREDIAG_API_STATUS_OK)
        {
			PANOS_LOG_INFO("[COREDIAG_API][CD->MW] GPV param=%s val=%s",DCF_GetParamName(param),DCF_Val2Str(param, (const PAN_PARAM_VAL*) &data_value));
            /* Send the response synchronously for the Get request */
			PANMW_M2P_GetParam_Response(request_handle, (PAN_PARAM_VAL*)&data_value);
        }
        else
        {
			PANOS_LOG_WARN("[COREDIAG_API][CD->MW] GPV failed! param=%s",DCF_GetParamName(param));
           /* Send the response in case of a failure */
            PANMW_M2P_Failure_Response(request_handle, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
        }
        
    } while ( 0 );

    COREDIAG_FUNCTION_EXIT("COREDIAG_PARAM_GetParam_Value",status);
    return ( status );
}


 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_SetParam
 *  Description   : This is the wrapper function that performs the Set operation
                    for Panorama Agent. This calls the CoreDiag Set API
 *  Parameters    : reqH - the request handle for the request
                    param - the parameter whose value is to be obtained
                    indexed_instance_list - the array of instances of the parameter
                    pVal - the value to b set
 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/
PANMW_STAT PANMW_P2M_SetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pVal)
{
    PANMW_STAT status = PANMW_STAT_OK;
    COREDIAG_API_STATUS COREDIAG_status = COREDIAG_API_STATUS_OK;

    if (pVal == NULL)
    {
        status = PANMW_STAT_INVALID_ARGUMENTS ;
    }
    else 
    {
        COREDIAG_status = COREDIAG_API_PARAM_SetParam_Value(reqH,param,(int32_t*)iVec,(COREDIAG_API_PARAMETER_VALUE *)pVal,NUM_INSTANCES);
        status = MapCoreDiagToPanReturn(COREDIAG_status);

    }
    return status;
}


/*****************************************************************************
 *
 *  Function Name : PANMW_P2M_Cmd
 *  Description   : This is the wrapper function that performs the list of Actions
                    for Panorama Agent. This calls the CoreDiag Action API
 *  Parameters    : reqH - the request handle for the request
                    cmd - the action to be done
                    attrib - the array of attributes 
                    attribCount - the count of the attributes
 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/
PANMW_STAT PANMW_P2M_Cmd(PANMW_REQ_H reqH, const char * cmd, const PANMW_CMD_ARG argv[], uint32_t argc)
{
    PANMW_STAT status = PANMW_STAT_OK;
    COREDIAG_API_STATUS COREDIAG_status = COREDIAG_API_STATUS_OK;
    if (cmd == NULL)
    {
        status = PANMW_STAT_INVALID_ARGUMENTS ;
    }
    else 
    {
        COREDIAG_status = COREDIAG_API_ACTION_Send_Command(reqH,(char*)cmd,(COREDIAG_API_ATTRIBUTE_OBJECT*)argv,argc);
        status = MapCoreDiagToPanReturn(COREDIAG_status);
    }
    return status;
}




 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_EnableValChangeNotification
 *  Description   : This is the wrapper function that enables a parameter for 
                    monitoring by the Panorama Agent. This calls the CoreDiag API
 *  Parameters    : param - the parameter whose value is to be obtained
                    indexed_instance_list - the array of instances of the parameter

 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/

PANMW_STAT PANMW_P2M_EnableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
    PANMW_STAT status = PANMW_STAT_OK;
    COREDIAG_API_STATUS COREDIAG_status = COREDIAG_API_STATUS_OK;
    COREDIAG_status = COREDIAG_API_PARAM_Value_Change_Notification_Enable(param,(int32_t*)iVec,NUM_INSTANCES);
    status = MapCoreDiagToPanReturn(COREDIAG_status);
    return status;
}

 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_DisableValChangeNotification
 *  Description   : This is the wrapper function that disables a parameter for
                    monitoring by the Panorama Agent. This calls the CoreDiag API
 *  Parameters    : param - the parameter whose value is to be obtained
                    indexed_instance_list - the array of instances of the parameter

 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/

void PANMW_P2M_DisableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
    COREDIAG_API_PARAM_Value_Change_Notification_Disable(param,(int32_t*)iVec,NUM_INSTANCES);
}

 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_EnableDriverThreshold
 *  Description   : This is the wrapper function that enables a parameter for
                    monitoring by the Panorama Agent, against a threshhold crossover.
                    This calls the CoreDiag API
 *  Parameters    : param - the parameter whose value is to be obtained
                    indexed_instance_list - the array of instances of the parameter
                    relation - the relation to be checked for the threshhols
                    pThresholdValue - the threshhold value     
 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/

PANMW_STAT PANMW_P2M_EnableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PANMW_RELATION relation, const PAN_PARAM_VAL* pThresholdVal)
{
    PANMW_STAT status = PANMW_STAT_OK;
    COREDIAG_API_STATUS COREDIAG_status = COREDIAG_API_STATUS_OK;
    if (pThresholdVal == NULL)
    {
        status = PANMW_STAT_INVALID_ARGUMENTS;
    }
    else 
    {
       COREDIAG_status = COREDIAG_API_PARAM_DriverThreshold_Enable(param,(int32_t*)iVec,NUM_INSTANCES,(COREDIAG_API_RELATION)relation,(COREDIAG_API_PARAMETER_VALUE *)pThresholdVal);
       status = MapCoreDiagToPanReturn(COREDIAG_status);
    }
    return status;
}

 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_DisableDriverThreshold
 *  Description   : This is the wrapper function that disables a parameter for
                    monitoring by the Panorama Agent, against a threshhold crossover.
                    This calls the CoreDiag API
 *  Parameters    : param - the parameter whose value is to be obtained
                    indexed_instance_list - the array of instances of the parameter
 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/

void PANMW_P2M_DisableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
    COREDIAG_API_PARAM_DriverThreshold_Disable(param,(int32_t*)iVec,NUM_INSTANCES);
}

 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_GetNumInstances
 *  Description   : This is the wrapper function that finds the number of 
                    instances available for a parameter. The minimum instance
                    returned is 1. This calls the CoreDiag API
 *  Parameters    : param - the parameter whose value is to be obtained
                    dimension - deault value of zero.
                    pNumInstances - the number of instances found
 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/

PANMW_STAT PANMW_P2M_GetNumInstances(PAN_PARAM param, int32_t dimension, int32_t *pNumInstances)
{
    PANMW_STAT status = PANMW_STAT_OK;
    COREDIAG_API_STATUS COREDIAG_status = COREDIAG_API_STATUS_OK;

    if (pNumInstances == NULL)
    {
        status = PANMW_STAT_INVALID_ARGUMENTS;
    }
    else 
    {
        COREDIAG_status = COREDIAG_API_PARAM_GetNumInstances(param,dimension,pNumInstances);
        status = MapCoreDiagToPanReturn(COREDIAG_status);
    }

    return status;
}

/* TODO TODO TODO E use the correct API/create internal API */
PANMW_STAT PANMW_P2M_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
	*pFirstIndex = 1u;
	return PANMW_P2M_GetNumInstances(param,dimension,(int32_t*) pNumInstances);
}

 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_ParamListCreate
 *  Description   : This is the wrapper function that calls the CoreDiag API 
                    for creating a list of parameters.
 *  Parameters    : reqH - the request handle
                    params - the parameters in the list 
                    numParams - the number of parameters in the list
 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_FAILED_TO_RETRIVE_DATA
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/

PANMW_STAT PANMW_P2M_ParamListCreate(PANMW_REQ_H reqH, const PAN_PARAM *params, uint32_t numParams)
{
    PANMW_STAT status = PANMW_STAT_OK;
    COREDIAG_API_STATUS COREDIAG_status = COREDIAG_API_STATUS_OK;
    if (params == NULL)
    {
        status = PANMW_STAT_INVALID_ARGUMENTS;
    }
    else 
    {
        COREDIAG_status = COREDIAG_API_LIST_ParamList_Create(reqH,(PAN_PARAM*) params,numParams);
        status = MapCoreDiagToPanReturn(COREDIAG_status);
    }
    return status;
}
 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_ParamListDestroy
 *  Description   : This is the wrapper function that calls the CoreDiag API
                    for destroying the list of parameters.
 *  Parameters    : reqH - the request handle
 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_FAILED_TO_RETRIVE_DATA
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/

PANMW_STAT PANMW_P2M_ParamListDestroy(PANMW_REQ_H reqH)
{
    PANMW_STAT status = PANMW_STAT_OK;
    COREDIAG_API_STATUS COREDIAG_status = COREDIAG_API_STATUS_OK;
    COREDIAG_status = COREDIAG_API_LIST_ParamList_Destroy(reqH);
    status = MapCoreDiagToPanReturn(COREDIAG_status);
    return status;
}
 /*****************************************************************************
 *
 *  Function Name : PANMW_P2M_NotifyAttrValue
 *  Description   : This is the wrapper function that is not implemented presently.
 *  Parameters    : attrCode 
                    pValue 
 *  Returns       : PANMW_STAT_NOT_SUPPORTED
 *
 *****************************************************************************/

PANMW_STAT PANMW_P2M_NotifyAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
    PANMW_STAT status = PANMW_STAT_NOT_SUPPORTED;
    return status;
}

 /*****************************************************************************
 *
 *  Function Name : MapCoreDiagToPanReturn
 *  Description   : This is a function that converts the return error codes of 
                    CoreDiag to Panorama error codes.
 *  Parameters    : status  - the corediag status to be converted
 *  Returns       : PANMW_STAT_OK
                    PANMW_STAT_ERR
                    PANMW_STAT_INVALID_ARGUMENTS
                    PANMW_STAT_FAILED_TO_RETRIVE_DATA
                    PANMW_STAT_INVALID_INSTANCE_NUMBER
 *
 *****************************************************************************/

PANMW_STAT MapCoreDiagToPanReturn(COREDIAG_API_STATUS status )
{
    PANMW_STAT pan_status = PANMW_STAT_OK;
    switch (status)
    {
        case COREDIAG_API_STATUS_OK:
        case COREDIAG_API_STATUS_GET_PARAM_SUCCESS:
        case COREDIAG_API_STATUS_GET_PARAM_IN_PROGRESS:
        case COREDIAG_API_STATUS_SET_PARAM_SUCCESS:
        case COREDIAG_API_STATUS_SET_PARAM_IN_PROGRESS:
        case COREDIAG_API_STATUS_ACTION_SUCCESS:
        case COREDIAG_API_STATUS_ACTION_IN_PROGRESS:
        case COREDIAG_API_STATUS_PARAM_MONITOR_REGISTER_SUCCESS:                
        case COREDIAG_API_STATUS_LIST_CREATE_SUCCESS:
        case COREDIAG_API_STATUS_LIST_DESTROY_SUCCESS:
        pan_status = PANMW_STAT_OK;
        break;

        case COREDIAG_API_STATUS_NOT_OK:
        case COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED:
        case COREDIAG_API_STATUS_LIST_DESTROY_FAILED:
        case COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED:
        case COREDIAG_API_STATUS_PARAM_MONITOR_REGISTER_FAILED:
        case COREDIAG_API_STATUS_ACTION_FAILED:
        case COREDIAG_API_STATUS_ACTION_PARAM_NOT_AVAILABLE:
        case COREDIAG_API_STATUS_SET_PARAM_MAX_REQUESTS_REACHED:
        case COREDIAG_API_STATUS_SET_PARAM_FAILED:
        case COREDIAG_API_STATUS_SET_PARAM_PARAM_NOT_AVAILABLE:
        case COREDIAG_API_STATUS_GET_PARAM_MAX_REQUESTS_REACHED:
        pan_status = PANMW_STAT_ERR;
        break;

        case COREDIAG_API_STATUS_INVALID_PARAMETER:
        case COREDIAG_API_STATUS_INVALID_HANDLE:
        case COREDIAG_API_STATUS_LIST_CREATE_NOT_SUPPORTED:
        pan_status = PANMW_STAT_INVALID_ARGUMENTS;
        break;

        case COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS:
        case COREDIAG_API_STATUS_PARAM_NOT_AVAILABLE:
        case COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE:
        case COREDIAG_API_STATUS_GET_PARAM_FAILED:
        case COREDIAG_API_STATUS_GET_PARAM_VALUE_NOT_AVAILABLE:
        pan_status = PANMW_STAT_FAILED_TO_RETRIVE_DATA;
        break;
        
        case COREDIAG_API_STATUS_NUM_INSTANCES_NOT_FOUND:
        pan_status = PANMW_STAT_INVALID_INSTANCE_NUMBER;
        break;

        default :
        pan_status = PANMW_STAT_ERR;
    }
    return pan_status;
}



