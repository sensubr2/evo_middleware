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

#include<stdio.h>

#include "panmw.h"
#include "corediag_params_api.h"
#include "corediag_debug.h"
#include "corediag_interfaces.h"

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_GetParamResponse
 *  Description   : This is the wrapper function that calls the Panorama Agent 
                    after obtaining the value of a parameter. 
 *  Parameters    : reqH - the request handle for the request
                    pValue - the value of the parameter obtained
 *  Returns       : None 
 *
 *****************************************************************************/

void COREDIAG_GetParamResponse(COREDIAG_API_REQ_H reqH, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    COREDIAG_MESSAGE_LOG("COREDIAG_GetParamResponse");
    PANMW_M2P_GetParam_Response(reqH,(PAN_PARAM_VAL*) pValue);
    
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_FailureResponse
 *  Description   : This is the wrapper function that calls the Panorama Agent
                    when the request has failed. 
 *  Parameters    : reqH - the request handle for the request
                    status - the code for the failure
 *  Returns       : None
 *
 *****************************************************************************/

void COREDIAG_FailureResponse(COREDIAG_API_REQ_H reqH, COREDIAG_API_STATUS status)
{
    PANMW_STAT pan_status = PANMW_STAT_ERR;
    COREDIAG_MESSAGE_LOG("COREDIAG_FailureResponse");
    pan_status = MapCoreDiagToPanReturn(status);
    PANMW_M2P_Failure_Response(reqH,pan_status); 
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_SetParamResponse
 *  Description   : This is the wrapper function that calls the Panorama Agent
                    after setting the value of a parameter
 *  Parameters    : reqH - the request handle for the request
 *  Returns       : None
 *
 *****************************************************************************/

void COREDIAG_SetParamResponse(COREDIAG_API_REQ_H reqH)
{
    COREDIAG_MESSAGE_LOG("COREDIAG_SetParamResponse");
    PANMW_M2P_SetParam_Response(reqH);
   
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_ActionParamResponse
 *  Description   : This is the wrapper function that calls the Panorama Agent
                    after performing an action/operation as requested by Panorama
 *  Parameters    : reqH - the request handle for the request
 *  Returns       : None
 *
 *****************************************************************************/

void COREDIAG_ActionParamResponse(COREDIAG_API_REQ_H reqH)
{
    char result[10] = "RESULT_OK";
    COREDIAG_MESSAGE_LOG("COREDIAG_ActionParamResponse");
    PANMW_M2P_Cmd_Response(reqH,result);
   
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_ListCreateResponse
 *  Description   : This is the wrapper function that calls the Panorama Agent
                    in response to a request to create a list of parameters.
 *  Parameters    : reqH - the request handle for the request
                    num - the number of members in the list 
 *  Returns       : None
 *
 *****************************************************************************/

void COREDIAG_ListCreateResponse(COREDIAG_API_REQ_H reqH, uint32_t num)
{
    COREDIAG_MESSAGE_LOG("COREDIAG_ListCreateResponse");
    PANMW_M2P_ParamListCreate_Response(reqH,num);
   
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_NotifyValueChange
 *  Description   : This is the wrapper function that calls the Panorama Agent
                    to notify a change in the value of the parameters requested 
                    to be monitored.
 *  Parameters    : param - the parameter to be monitored for value change
                    instanceIndexes[] - the array of instances of the parameter
                    pNewVal - the new value of the parameter
 *  Returns       : None
 *
 *****************************************************************************/

void COREDIAG_NotifyValueChange(int param, int32_t instanceIndexes[], 
                                const COREDIAG_API_ABSTRACT_DATA_STORAGE* pNewVal)
{
    COREDIAG_MESSAGE_LOG("COREDIAG_NotifyValueChange");
    PANMW_M2P_NotifyValChanged(param, instanceIndexes, (const PAN_PARAM_VAL*)pNewVal);

}


 /*****************************************************************************
 *
 *  Function Name : COREDIAG_NotifyDriverThreshholdCrossed
 *  Description   : This is the wrapper function that calls the Panorama Agent
                    to notify a change in the value of the parameters requested
                    to be monitored against a threshhold value.
 *  Parameters    : param - the parameter to be monitored for value change
                    instanceIndexes[] - the array of instances of the parameter
 *  Returns       : None
 *
 *****************************************************************************/

void COREDIAG_NotifyDriverThreshholdCrossed(int param, int32_t instanceIndexes[])
{
    COREDIAG_MESSAGE_LOG("COREDIAG_NotifyDriverThreshholdCrossed");
    PANMW_M2P_NotifyDriverThresholdCrossed(param, instanceIndexes);
}


