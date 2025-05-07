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
*  File Name       : surfaceplane.h
*  Description     : It contains surfaceplane API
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

extern int32_t makeSurfacePlaneFreezable(DavinciDynamicPlaneNode *plane, BOOLEAN enable);

extern int32_t freezeSurfacePlane(DavinciDynamicPlaneNode *plane);

extern int32_t unFreezeSurfacePlane(DavinciDynamicPlaneNode *plane);

extern BOOLEAN canRenderSurfacePlane(DavinciDynamicPlaneNode *plane);

extern int32_t destroySurfacePlane(DavinciDynamicPlaneNode *plane);

extern int32_t setSurfacePlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility);

extern DavinciRect getSurfacePlaneOutputWindow(DavinciDynamicPlaneNode *plane);

extern int32_t setSurfacePlaneParams(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId);
