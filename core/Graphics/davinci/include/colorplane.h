/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*  
*  File Name       : colorplane.h
*  Description     : It contains colorplane specific API
*  Author          :  Shailesh Alva
*  Module/Component: Graphics
*  Date            : 15-10-2012
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

extern int32_t makeColorPlaneFreezable(DavinciDynamicPlaneNode *plane, BOOLEAN enable);
extern int32_t freezeColorPlane(DavinciDynamicPlaneNode *plane);
extern int32_t unFreezeColorPlane(DavinciDynamicPlaneNode *plane);
extern BOOLEAN canRenderColorPlane(DavinciDynamicPlaneNode *plane);
extern int32_t destroyColorPlane(DavinciDynamicPlaneNode *plane);
extern int32_t setColorPlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility);
extern DavinciRect getColorPlaneOutputWindow(DavinciDynamicPlaneNode *plane);
extern int32_t setColorPlaneParams(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId);

