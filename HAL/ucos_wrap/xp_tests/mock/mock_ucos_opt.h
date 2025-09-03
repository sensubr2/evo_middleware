/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  ucos_wrap
*  Task/Module Name    :  ucos wrapper
*  File Name           :  mock_ucos_opt.h
*  Description         :  mock header file for the all functions in ucos_opt.c
*
******************************************************************************/

#ifndef __NPM_DEPENDENCIE_H__
#define __NPM_DEPENDENCIE_H__

static OS_STATUS NPM_OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                                            UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                                            ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValueOnCondition("OSQEasyPostSyncTimeout",
                                                                         &return_value,
                                                                         sizeof(return_value),
                                                                         1,
                                                                         &payload,
                                                                         payload_size)))
    {
        if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue("OSQEasyPostSyncTimeout",
                                                                    &return_value,
                                                                    sizeof(return_value))))
        {
                NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
        }
    }
    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValueOnCondition("OSQEasyPostSyncTimeout",
                                                                            8,
                                                                            ret_pl,
                                                                            ret_pl_sz,
                                                                            1,
                                                                            &payload,
                                                                            payload_size)))
    {
        /*
        ** Get the default value of 'rounded_value' given in the test case.
        ** This should be called only when previous condition call fails.
        */
        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue("OSQEasyPostSyncTimeout",
                                                                 8,
                                                                 ret_pl,
                                                                 ret_pl_sz)))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d", npf_status));
        }
    }

    if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValueOnCondition("OSQEasyPostSyncTimeout",
                                                                            1,
                                                                            payload,
                                                                            payload_size,
                                                                            3,
                                                                            pevent,
                                                                            sizeof(OS_EVENT))))
    {
        /*
        ** Get the default value of 'rounded_value' given in the test case.
        ** This should be called only when previous condition call fails.
        */
        if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValue("OSQEasyPostSyncTimeout",
                                                                 1,
                                                                 payload,
                                                                 payload_size)))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d", npf_status));
        }
    }
    return return_value;
}

static void NPM_OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{

}

static OS_STATUS NPM_OSSemPost(OS_EVENT *pevent)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS   return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "OSSemPost",
                                                    &return_value,
                                                    sizeof(OS_STATUS))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}

#endif /* __NPM_DEPENDENCIE_H__ */


