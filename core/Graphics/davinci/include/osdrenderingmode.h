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
*  File Name           : osdrenderingmode.h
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


#ifndef _OSDRENDERINGMODE_H
#define _OSDRENDERINGMODE_H


/* Rendering models. */
typedef enum tagDavinciOSDRenderingModel
{
	MODEL_SAME_DEPTH_FOR_PLANES = 0,  			 /* Late replication of OSD - OPTIMIZED APPROACH, used when plane depths are same */
	MODEL_PER_PLANE_DEPTH,				/*  Early replication - Done while compositing in Backbuffer. Used if plane depths are different */
	MODEL_INVALID
}DavinciStereoscopicOSDRenderingModel;

/* Stereoscopic OSD Render Settings */
typedef struct tagDavinciStereoscopicSettings
{
	int16_t mPlaneDisparityValues[DAVINCI_PLANE_TYPE_INVALID];
	DavinciStereoscopicOSDRenderingModel mCurrentOSDRenderingModel;
}DavinciStereoscopicSettings;


/**
* To set a rendering mode.
*
* @param   mode    - The rendering mode to set.
* @param   config  - Pointer to the disparity config structure specifying the initial depth info for planes.
*						- Ignored when mode is DAVINCI_RENDERING_MODE_NORMAL. NULL can be passed
*						- For Side By Side / Top And Bottom modes valid depth configuration is expected
* @return  STATUS  - Status of the operation.
*
*/
int32_t OSDRenderingMode_SetMode(DavinciOSDRenderingMode mode, DavinciDisparityConfig *config);

/**
* To get the current rendering mode.
*
* @param   mode    - Pointer to the variable for the function to return the current mode.
* @return  STATUS  - Status of the operation.
*
*/
int32_t OSDRenderingMode_GetMode(DavinciOSDRenderingMode *mode);

/**
*   To get the plane disparity value.
*
* @param  planeType - Requested plane id.
* @param disparity  - (out parameter) to store the disparity
*
* @return  - Status of the operation.
*
*/
int32_t OSDRenderingMode_S3DGetPlaneDisparityValue (DavinciPlaneType plane, int16_t *disparity);


/**
*   To get the current rendering model.
*
* @param  - void
*
* @return  - Current Stereoscopic rendering model
*
*/
DavinciStereoscopicOSDRenderingModel OSDRenderingMode_S3DGetRenderingModel (void);


/**
*   To intialize the OSD render settings. Starts in normal mode .
*
* @param  - void
*
* @return  - void.
*
*/
void OSDRenderingMode_Init(void);


#endif //_OSDRENDERINGMODE_H

