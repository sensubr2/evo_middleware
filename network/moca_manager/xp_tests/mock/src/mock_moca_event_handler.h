/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Novaprova
*  Task/Module Name  : moca_manager
*  File Name         : Mock_moca_event_handler.h
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       :Dependendency for NP test cases for moca_event_handler.c
*

******************************************************************************/


#ifndef __NPM_DEPENDENCIE_H__
#define __NPM_DEPENDENCIE_H__


/*******************************************************************************
 *  Function Name : NPM_xmoca_get_caps_ex_versions
 *  Description   : Mock behaviour for xmoca_get_caps_ex_versions
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_get_event( int32_t fd,XMoCAEvent * xmoca_event)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_get_event",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }

        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                    "xmoca_get_event",
                                                    2,
                                                    xmoca_event,
                                                    sizeof(uint32_t))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
        
    return return_value;
}


#endif
