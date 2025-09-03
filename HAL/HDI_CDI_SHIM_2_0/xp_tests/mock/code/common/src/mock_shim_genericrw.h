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
*  Project Name        :  hdicdishim2
*  Task/Module Name    :  hdicdishim2
*  File Name           :  mock_shim_genericrw.h
*  Description         :  mock header file for the all functions in shim_genericrw.c
*
******************************************************************************/

#ifndef __NPM_SHIM_GENERICRW_H__
#define __NPM_SHIM_GENERICRW_H__

static STATUS NPM_HDISHIM_RF_GenericRWWriteData(_in_ HDISHIM_RF4CE_GENERICRW_DATA * write_data)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS      return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "HDISHIM_RF_GenericRWWriteData",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }

    return return_value;
}

#endif /* __NPM_SHIM_GENERICRW_H__ */


