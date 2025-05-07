/*******************************************************************************
 *            Copyright (c) 2015       :  CISCO                                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mock_voice_detector.h
 *
 *
 *
 *
 *  $$Author: Gaurav Sharma $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
 
 
#ifndef _MOCK_VOICE_DETECTOR_H_
#define _MOCK_VOICE_DETECTOR_H_
 
static STATUS NPM_VAD_DestroySession( _in_ VAD_HANDLE handle)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "VAD_DestroySession",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }


    return return_value;
}

static STATUS NPM_VAD_CreateSession( _in_ VAD_HANDLE handle)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "VAD_CreateSession",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}

#endif /*_MOCK_VOICE_DETECTOR_H_*/