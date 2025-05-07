/*
#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  mock_nw_dev_selection.h
#  Version      :
#  Type of file :  mock header
#  Project      :
#  Description  :  
#
##############################################################################
*/

#ifndef __MOCK_NWDEVSELECTION_H__
#define __MOCK_NWDEVSELECTION_H__
#ifdef ENABLE_NW_USER_PREF_WITHOUT_REBOOT
static STATUS NPM_SetNwPreferencePriority(NW_DEV_TYPE dev_type)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValue(
                                                    "SetNwPreferencePriority",
                                                    1,
                                                    &dev_type,
                                                    sizeof(dev_type))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_checkExpectParamValue() failed with npf_status: %d",
            npf_status));
    }

    return return_value;
}

static STATUS NPM_UpdateIPInterfaceDetailsAndSelectForConnect(NW_DEV_TYPE nw_device_type,
                           OPER_STATUS operation_status, IP_IF_TYPE iface_type)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    STATUS return_value = OK;

   if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "UpdateIPInterfaceDetailsAndSelectForConnect",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
            npf_status));
    }
    return return_value;
}
#endif
#endif
