/* *****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*  
*  File Name       : xeglplane.h
*  Description     : It contains surfaceplane API
*  Author          :  Shailesh Alva
*  Module/Component: Graphics
*  Date            : 15-10-2012
********************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
*******************************************************************************/
#ifndef _XEGLPLANE_H_
#define _XEGLPLANE_H_ 


int32_t GFXIPCServer_createPlane(GFX_IPC_FN_TYPE_CREATE_PLANE input, GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN *output);
int32_t GFXIPCServer_destroyPlane(int32_t clientID, void *planeHandle); 
int32_t GFXIPCServer_setPlaneVisibility(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY inputParams ); 


#endif
