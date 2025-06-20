/* ****************************************************************************
*  Copyright (c) 2008  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  animagik
*  Task/Module Name    :  animagik
*  Description	       :  Internal Interfaces for animagik Modules
*  File Name           :  axhost.h
*  Author              :
*  Originated          :
*
******************************************************************************/
#ifndef _AXHOST_H
#define _AXHOST_H

/***********************************************************
*  Function Name : AXHost_SetSysInfo
*  Description   : Updates the system information
*  Parameters    : _in_ AX_INIT *axSysInfo
*  Returns       :
************************************************************/
AX_ERROR_CODE AXHost_SetSysInfo(_in_ AX_INIT *axSysInfo);
/************************************************
*  Function Name : AXHost_ClearSysInfo
*  Description   : Clears the host configuration information
*************************************************/
void AXHost_ClearSysInfo(void);
/**************************************************
*  Function Name : AXHost_Lock
*  Description   :
*  Parameters    :
*  Returns       :
***************************************************/
void AXHost_Lock(void);
/**************************************************
*  Function Name : AXHost_UnLock
*  Description   :
*  Parameters    :
*  Returns       :
***************************************************/
void AXHost_UnLock(void);
/**************************************************
*  Function Name : AXHost_Malloc
*  Description   :
*  Parameters    : _in_ AX_UINT32 size
*  Returns       : Returns memory pointer
***************************************************/
void* AXHost_Malloc(_in_ AX_UINT32 size);
/**************************************************
*  Function Name : AXHost_Free
*  Description   :
*  Parameters    : _in_ void *mem
*  Returns       :
***************************************************/
void AXHost_Free(_in_ void *mem);
/**************************************************
*  Function Name : AXHost_RenderImageList
*  Description   :
*  Parameters    : _in_ AX_BLIT_STRUCT axBlitStructArray, _in_ AX_UINT8 numOfOps
*  Returns       : Returns appropriate error code
***************************************************/
AX_ERROR_CODE AXHost_RenderImageList(_in_ AX_BLIT_STRUCT axBlitStructArray, _in_ AX_UINT8 numOfOps);
/**************************************************
*  Function Name : AXHost_GetMaximumClientsCount
*  Description   :
*  Parameters    :
*  Returns       : Returns the number of clients supported.
***************************************************/
AX_UINT8 AXHost_GetMaximumClientsCount(void);

#endif /* _AXHOST_H */
