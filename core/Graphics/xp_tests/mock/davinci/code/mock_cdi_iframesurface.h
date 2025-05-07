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
#  File Name    :  mock_cdi_iframesurface.h
#  Version      :
#  Type of file :  mock header
#  Project      :
#  Description  :  
#
##############################################################################
*/
#ifndef __NPM_DAVINCI_IFRAMESURFACE_H__
#define __NPM_DAVINCI_IFRAMESURFACE_H__
 
static void NPM_iframesurface_getSurfaceDimension(Dimension *iframe_surf_dimension)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                   "iframesurface_getSurfaceDimension",
                                                    1,
                                                    iframe_surf_dimension,
                                                    sizeof(Dimension))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
}

int32_t NPM_iframesurface_reconfigure(uint16_t width, uint16_t height)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValue(
                                                "iframesurface_reconfigure",
                                                0,
                                                NULL,
                                                0)))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
            npf_status));
    }
    return 0;
}
#endif /* __NPM_DAVINCI_IFRAMESURFACE_H___ */
