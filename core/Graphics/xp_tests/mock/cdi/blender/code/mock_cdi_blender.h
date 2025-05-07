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
#  File Name    :  mock_cdi_blender.h
#  Version      :
#  Type of file :  mock header
#  Project      :
#  Description  :  
#
##############################################################################
*/

#ifndef __NPM_CDI_BLENDER_H__
#define __NPM_CDI_BLENDER_H__

static BOOLEAN NPM_cdiblender_isHDBlenderAvailable();
 
static BOOLEAN NPM_cdiblender_isHDBlenderAvailable()
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    uint32_t    return_value = 0;
 
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                "cdiblender_isHDBlenderAvailable",
                                                &return_value,
                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}
#endif /* __NPM_CDI_BLENDER_H__ */
