/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  DV3 -
*  File Name           : davinciapi_osdrenderingmode.c
*  Author              :  Bonnie M
*  Originated          :
*
*  Description         :  APIs to support various OSD Rendering modes.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
******************************************************************************/

#include <stdlib.h>
#include <stddef.h>
#include <string.h>

#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinciglob.h"
#include "davinci2d.h"
#include "softwarerender.h"
#include "davinciwm.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "api_cmm.h"

#include "osdrenderingmode.h"


/************************************************************************************************************************************
 * To set a rendering mode.
 *
 * @param   mode    - The rendering mode to set. Following are the list of rendering modes allowed...
*							DAVINCI_OSD_RENDERING_MODE_NORMAL
*							DAVINCI_OSD_RENDERING_MODE_STEREOSCOPIC_SIDE_BY_SIDE.
 * @param   config  - Pointer to the disparity config structure specifying the initial depth info for planes.
 *						- Ignored when mode is DAVINCI_RENDERING_MODE_NORMAL. NULL can be passed
 *						- For Side By Side mode valid depth configuration is expected
 * @return  STATUS  - Status of the operation.
 *
  ************************************************************************************************************************************/
int32_t daVinci3_SetRenderingMode(WINDOW_MANAGER_CLIENT_ID clientID, DavinciOSDRenderingMode mode, DavinciDisparityConfig *config)
{
    int32_t status = daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetRenderingMode Entry\n"));
    if (status == ERR_DAVINCI_OK)
    {
		status = OSDRenderingMode_SetMode(mode, config);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetRenderingMode Exit, retVal = %d\n", status));
	return status;
}

/************************************************************************************************************************************
 * To get the current rendering mode.
 *
 * @param   mode    - Pointer to the variable for the function to return the current mode.
 * @return  STATUS  - Status of the operation.
 *
 ************************************************************************************************************************************/
int32_t daVinci3_GetRenderingMode(WINDOW_MANAGER_CLIENT_ID clientID, DavinciOSDRenderingMode *mode)
{
    int32_t status = daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetRenderingMode Entry\n"));
    if (status == ERR_DAVINCI_OK)
    {
        status = OSDRenderingMode_GetMode(mode);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetRenderingMode Exit, retVal = %d\n",status));
	return status;
}


