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
#  File Name    :  mock_cdi_hd.h
#  Version      :
#  Type of file :  mock header
#  Project      :
#  Description  :  
#
##############################################################################
*/

#ifndef __MOCK_CDI_HD_H__
#define __MOCK_CDI_HD_H__

#include <common.h>

#include "cdi_blitter.h"
#include "cdi.h"

typedef enum _cdi_device_attributes
{
    DAVINCI_INPUT_SCREEN_WIDTH,
    DAVINCI_INPUT_SCREEN_HEIGHT,
    CDI_SURFACE_HD_WIDTH,
    CDI_SURFACE_HD_HEIGHT,
    CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH,
    CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT
}CDI_DEVICE_ATTRIBUTES;

static int set_up(void)
{
    return 0;
}

static void NPM_clearBackBuffer(void)
{
}

static void NPM_setCdiDeviceAttributes(CDI_DEVICE_ATTRIBUTES key, uint16_t value)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    
    if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValueOnCondition(
                                                "setCdiDeviceAttributes",
                                                1,
                                                &key,
                                                sizeof(CDI_DEVICE_ATTRIBUTES),
                                                2,
                                                &value,
                                                sizeof(uint16_t))))
    {
        if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValue(
                                                    "setCdiDeviceAttributes",
                                                    2,
                                                    &value,
                                                    sizeof(uint16_t))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
    }
}

static STATUS NPM_CORE_SetScreenDimension(USHORT new_width, USHORT new_height)
{
    return ERR_DAVINCI_OK;
}

static void NPM_clearAnimPlane()
{
}

static void NPM_clearPrimaryHDOutputSurface(void)
{
}

static int32_t NPM_CdiReconfigureHDOutputSurface(uint16_t width, uint16_t height, uint16_t act_output_scrn_width, uint16_t act_output_scrn_height, uint32_t resolution)    
{
    return ERR_DAVINCI_OK;
}

#endif /* __MOCK_CDI_HD_H__ */

