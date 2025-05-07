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
*  Description     : It contains xeglplane API
*  Author          : Ruchi Gupta
*  Module/Component: Graphics
*  Date            : 15-10-2013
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


int32_t createXEGLStreamPlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane);
int32_t destroyXEGLStreamPlane(DavinciDynamicPlaneNode *plane);
BOOLEAN isXEGLStreamPlaneVisible(DavinciDynamicPlaneNode *plane);
int32_t setXEGLStreamPlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility);
BOOLEAN canRenderXEGLPlane(DavinciDynamicPlaneNode *plane);
int32_t releaseBitmapBufferToStream(DavinciDynamicPlaneNode *plane);
int32_t setXEGLPlaneParams(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId);


#endif
