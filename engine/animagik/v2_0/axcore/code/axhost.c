/* *************************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Animagik
*  Task/Module Name    :  Animagik
*  Description         :  Contains animation host configuration api's
*  File Name           :  axhost.c
*  Author              :
*  Originated          :
*
***************************************************************************************/

/**********************************************************************************************************************/
/*****************************************************INCLUDES*********************************************************/
/**********************************************************************************************************************/
#include <string.h>
#include "axtype.h"
#include "apiaxsys.h"
#include "axcorecom.h"
#include "axhost.h"

AX_INIT ax_info = {0};
/*************************************************************************************************************************/
/*******************************************PUBLIC FUNCTION DEFINITIONS***************************************************/
/************************************************************************************************************************/
/*************************************************************************************************************************
*  Function Name : AXHost_SetSysInfo
*  Description   : Updates the host configuration information
*  Parameters    : _in_ AX_INIT *axSysInfo
*  Returns       :
*************************************************************************************************************************/
AX_ERROR_CODE AXHost_SetSysInfo(_in_ AX_INIT *axSysInfo)
{
    AX_ERROR_CODE rc = AX_OK;
    if(axSysInfo != NULL)
    {
        ax_info = *axSysInfo;
    }
    else
    {
        rc = AX_BAD_PARAM;
        AX_DEBUG_LEVEL_0(("\nAxHost.c:AXHost_SetSysInfo(): invalid AxHost cfg"));
    }
    return rc;
}
/************************************************
*  Function Name : AXHost_ClearSysInfo
*  Description   : Clears the host configuration information
*************************************************/
void AXHost_ClearSysInfo(void)
{
    memset(&ax_info, 0, sizeof(ax_info));
}
/*****************************************************************
*  Function Name : AXHost_Lock
*  Description   : Animation objects need to be protected from concurrent access.
*                         This locks the animation instaces to gain exclussive access.
******************************************************************/
void AXHost_Lock(void)
{
    if(ax_info.pfExclusiveLock != NULL)
    {
        ax_info.pfExclusiveLock();
    }
    else
    {
        AX_DEBUG_LEVEL_0(("\nAxHost.c:AXHost_Lock(): invalid AxHost cfg"));
    }
}
/**************************************************
*  Function Name : AXHost_UnLock
*  Description   : Animation objects need to be protected from concurrent access.
*                  This unlocks exclussive access animation instaces.
***************************************************/
void AXHost_UnLock(void)
{
    if(ax_info.pfExclusiveUnLock != NULL)
    {
       ax_info.pfExclusiveUnLock();
    }
    else
    {
        AX_DEBUG_LEVEL_0(("\nAxHost.c:AXHost_UnLock(): invalid AxHost cfg"));
    }
}
/**************************************************
*  Function Name : AXHost_Malloc
*  Description   : allocates memory
*  Parameters    : _in_ AX_UINT32 size
*  Returns       : Returns memory pointer
***************************************************/
void* AXHost_Malloc(_in_ AX_UINT32 size)
{
    if(ax_info.pfMalloc != NULL)
    {
        return ax_info.pfMalloc(size);
    }
    else
    {
        AX_DEBUG_LEVEL_0(("\nAxHost.c:AXHost_Malloc(): invalid AxHost cfg"));
        return (void*)NULL;
    }
}
/**************************************************
*  Function Name : AXHost_Free
*  Description : frees allocated memory
*  Parameters : _in_ void *mem
***************************************************/
void AXHost_Free(_in_ void *mem)
{
    if(ax_info.pfFree != NULL)
    {
        ax_info.pfFree (mem);
    }
    else
    {
        AX_DEBUG_LEVEL_0(("\nAxHost.c:AXHost_Free(): invalid AxHost cfg"));
    }
}
/**************************************************
*  Function Name : AXHost_RenderImageList
*  Description : Graphics Blit API - called by AE to render images
*  Parameters : _in_ AX_BLIT_STRUCT axBlitStructArray, _in_ AX_UINT8 numOfOps
*  Returns : Returns appropriate error code
***************************************************/
AX_ERROR_CODE AXHost_RenderImageList(_in_ AX_BLIT_STRUCT axBlitStructArray, _in_ AX_UINT8 numOfOps)
{
    AX_ERROR_CODE rc = AX_ERROR;
    if(ax_info.pfRenderImageList != NULL)
    {
        rc = (ax_info.pfRenderImageList)( &axBlitStructArray, numOfOps);
    }
    else
    {
        AX_DEBUG_LEVEL_0(("\nAxHost.c:AXHost_RenderImageList(): invalid AxHost cfg"));
    }
    return rc;
}
/**************************************************
*  Function Name : AXHost_GetMaximumClientsCount
*  Description : Returns the number of clients supported.
*  Returns : Returns the number of clients supported.
***************************************************/
AX_UINT8 AXHost_GetMaximumClientsCount(void)
{
    return ax_info.maxNoOfClients;
}

