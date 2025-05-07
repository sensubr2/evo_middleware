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
*  File Name           :  osdrenderingmode.c
*  Author              :  Bonnie M
*  Originated          :
*
*  Description         :  Functions to support various OSD Rendering Modes.
*
******************************************************************************/


#include "davinci2d.h"
#include "davincidebug.h"
#include "osdrenderingmode.h"
#include "cdi.h"
#include "dal_init.h"
#include "davinci_compositor.h"


/***********************static variables *******************/
/* The stereoscopic render settings. */
static DavinciStereoscopicSettings f_S3dSettings;
/* Variable which stores the current rendering mode. */
static DavinciOSDRenderingMode f_CurrentOSDRenderingMode;

static const int16_t STEREO3D_MIN_HSHIFT_ALLOWED = 0;
static const int16_t STEREO3D_MAX_HSHIFT_ALLOWED = 20;

/***********static functions********************************/
/**
*   To set the plane disparity value.
*
* @param  plane - Plane id.
* @param  disparity - disparity to set for the plane
*
* @return  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_S3DSetPlaneDisparityValue(DavinciPlaneType plane, int16_t disparity);

/**
*   To set the current rendering model.
*
* @param  - model - The model to set.
*
* @return  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_S3DSetCurrentRenderingModel( DavinciStereoscopicOSDRenderingModel model);

/**
*   To set the stereoscopic rendering mode.
*
* @param  - config - The disparity configuration.
*
* @return  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_S3DSetRenderingMode(DavinciDisparityConfig *config);

/**
*   To acquire the lock
*
* @param  - void
*
* @return  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_GetLock(void);

/**
*   To release the lock
*
* @param  -void
*
* @return  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_ReleaseLock(void);

/**
* To identify the current rendering model.
*
* @param   mode    - Pointer to the variable for the function to return the current model.
* @return  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_S3DIdentifyRenderingModel(DavinciStereoscopicOSDRenderingModel *model);


/**
* To Initialze the OSD render data. Called while initializing the graphics module. Initializes with 0 disparity.
*
* @param  void    - Pointer to the variable for the function to return the current model.
* @return  void
*
*/
static void OSDRenderingMode_S3DInitSettings(void);

/**
* Utility function to validate the DavinciDisparityConfig values for stereoscopic side by side mode.
*
* @param   mode    - Pointer to the DavinciDisparityConfig which needs to be verified.
* @return  BOOLEAN  - Returns TRUE  if a valid disparityconfig else FALSE
*
*/
static BOOLEAN OSDRenderingMode_S3DValidateDisparityConfig(DavinciDisparityConfig *config);


/**
*   To acquire the lock
*
* @param  -void
*
* @return  STATUS  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_GetLock(void)
{
	int32_t rc = cdi_refreshLock(0);
	return rc;
}

/**
*   To release the lock
*
* @param  -void
* @return  STATUS  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_ReleaseLock(void)
{
	int32_t rc = cdi_refreshUnLock();
	return rc;
}

void OSDRenderingMode_Init(void)
{
	OSDRenderingMode_SetMode(DAVINCI_OSD_RENDERING_MODE_NORMAL, NULL);
	OSDRenderingMode_S3DInitSettings();
}
/**
* To set a rendering mode.
*
* @param   mode    - The rendering mode to set. This APIs is called if there is a request for a new OSD rendering mode.
* @param   config  - Pointer to the disparity config structure specifying the initial depth info for planes.
*						- Ignored when mode is DAVINCI_RENDERING_MODE_NORMAL. NULL can be passed
*						- For Side By Side mode valid depth configuration is expected
*						  If NULL is passed then default internal values are used.
* @return  STATUS  - Status of the operation.
*
*/
int32_t OSDRenderingMode_SetMode(DavinciOSDRenderingMode mode, DavinciDisparityConfig *config)
{
	int32_t retVal = ERR_DAVINCI_BADPARAM;

	DBG((CVR_API, MOD_DAL, "OSDRenderingMode_SetMode Entry\n"));
	if (mode == DAVINCI_OSD_RENDERING_MODE_NORMAL)
	{
		retVal = OSDRenderingMode_GetLock();
		if (retVal == ERR_DAVINCI_OK)
		{
			f_CurrentOSDRenderingMode = mode;
			retVal = OSDRenderingMode_ReleaseLock();
		}

	}
	else if (mode == DAVINCI_OSD_RENDERING_MODE_STEREOSCOPIC_SIDE_BY_SIDE && config != NULL)
	{
		retVal = OSDRenderingMode_S3DSetRenderingMode(config);
	}
	if (retVal == ERR_DAVINCI_OK)
	{
		CDITriggerFullScreenRefreshAndClearPrimaryHShiftDeltaArea();
	}
	DBG((CVR_API, MOD_DAL, "OSDRenderingMode_SetMode Exit, retVal = %d\n", retVal));
	return retVal;
}

/**
* To get the current rendering mode.
*
* @param   mode    - Pointer to the variable for the function to return the current mode.
* @return  STATUS  - Status of the operation.
*
*/
int32_t OSDRenderingMode_GetMode(DavinciOSDRenderingMode *mode)
{
	int32_t retVal = ERR_DAVINCI_BADPARAM;
	DBG((CVR_API, MOD_DAL, "OSDRenderingMode_GetMode Entry\n"));

	if (mode != NULL)
	{
		OSDRenderingMode_GetLock();
		*mode = f_CurrentOSDRenderingMode;
		OSDRenderingMode_ReleaseLock();

		retVal = ERR_DAVINCI_OK;
	}

	DBG((CVR_API, MOD_DAL, "OSDRenderingMode_GetMode Exit, retVal = %d\n", retVal));
	return retVal;
}



/**
*   To get the plane disparity value.
*
* @param  planeType - Requested plane id.
* @param disparity  - (out parameter) to store the disparity
*
* @return  STATUS  - Status of the operation.
*
*/
int32_t OSDRenderingMode_S3DGetPlaneDisparityValue (DavinciPlaneType plane, int16_t *disparity)
{
	int32_t retVal = ERR_DAVINCI_BADPARAM;
	if (disparity != NULL)
	{
		retVal = OSDRenderingMode_GetLock();

		if (retVal == ERR_DAVINCI_OK)
		{
			*disparity = f_S3dSettings.mPlaneDisparityValues[plane];
			retVal = OSDRenderingMode_ReleaseLock();
		}
	}
	return retVal;
}

/**
*   To set the plane disparity value.
*
* @param  plane - Plane id.
* @param  disparity - disparity to set for the plane
*
* @return  STATUS  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_S3DSetPlaneDisparityValue(DavinciPlaneType plane, int16_t disparity)
{
	int32_t retVal = OSDRenderingMode_GetLock();

	if (retVal == ERR_DAVINCI_OK)
	{
		f_S3dSettings.mPlaneDisparityValues[plane] = disparity;
		retVal = 	OSDRenderingMode_ReleaseLock();
	}
	return retVal;
}

/**
*   To get the current rendering model.
*
* @param  - void
*
* @return  Current Stereoscopic rendering model
*
*/
DavinciStereoscopicOSDRenderingModel OSDRenderingMode_S3DGetRenderingModel(void)
{
	DavinciStereoscopicOSDRenderingModel curModel = MODEL_INVALID;
	OSDRenderingMode_GetLock();
	if (f_CurrentOSDRenderingMode == DAVINCI_OSD_RENDERING_MODE_STEREOSCOPIC_SIDE_BY_SIDE)
	{
		curModel = f_S3dSettings.mCurrentOSDRenderingModel;
	}
	OSDRenderingMode_ReleaseLock();
	return curModel;
}

/**
*   To set the current rendering model.
*
* @param  - model - The model to set.
*
* @return  STATUS  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_S3DSetCurrentRenderingModel(DavinciStereoscopicOSDRenderingModel model)
{
	int32_t retVal = OSDRenderingMode_GetLock();

	if (retVal == ERR_DAVINCI_OK)
	{
		f_S3dSettings.mCurrentOSDRenderingModel = model;
		retVal = 	OSDRenderingMode_ReleaseLock();
	}
	return retVal;
}

/**
* To set the stereoscopic rendering mode
*
* @param   config - Pointer to the disparity config structure
* @return  STATUS  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_S3DSetRenderingMode(DavinciDisparityConfig *config)
{
	int32_t retVal = ERR_DAVINCI_BADPARAM;
	int32_t depthInfoCounter = 0;
	DavinciPlaneType planeType = DAVINCI_PLANE_TYPE_INVALID;
	int16_t tempDisparity = 0;
	DavinciStereoscopicOSDRenderingModel tempModel = MODEL_INVALID;

	if(OSDRenderingMode_S3DValidateDisparityConfig(config) == FALSE)
	{
		DBG((CVR_ERR, MOD_DAL, "OSDRenderingMode_S3DSetRenderingMode \n"));
		return retVal;
	}
	depthInfoCounter = 0;
	while (depthInfoCounter < config->infoCount)
	{
		planeType = config->disparityInfo[depthInfoCounter].type;
		tempDisparity = config->disparityInfo[depthInfoCounter].disparity;

		retVal = OSDRenderingMode_S3DSetPlaneDisparityValue(planeType, tempDisparity);
		depthInfoCounter++;
	}
	retVal = OSDRenderingMode_S3DIdentifyRenderingModel(&tempModel);
	if (retVal == ERR_DAVINCI_OK)
	{
		OSDRenderingMode_S3DSetCurrentRenderingModel(tempModel);
		OSDRenderingMode_GetLock();
		f_CurrentOSDRenderingMode = DAVINCI_OSD_RENDERING_MODE_STEREOSCOPIC_SIDE_BY_SIDE;
		OSDRenderingMode_ReleaseLock();
	}

	return retVal;
}


/**
* To identify the current rendering model.
*
* @param   mode    - Pointer to the variable for the function to return the current model.
* @return  STATUS  - Status of the operation.
*
*/
static int32_t OSDRenderingMode_S3DIdentifyRenderingModel(DavinciStereoscopicOSDRenderingModel *model)
{
	int32_t retVal = ERR_DAVINCI_BADPARAM;
	int32_t i = 0;
	int16_t tempDisparityVal = f_S3dSettings.mPlaneDisparityValues[0];

	if (model != NULL)
	{
		*model = MODEL_SAME_DEPTH_FOR_PLANES;

		for(i = 1; i < DAVINCI_PLANE_TYPE_INVALID; i++)
		{
			if(tempDisparityVal != f_S3dSettings.mPlaneDisparityValues[i])
			{
				*model = MODEL_PER_PLANE_DEPTH;
			}
		}

		retVal = ERR_DAVINCI_OK;
	}

	return retVal;
}

/**
* To Initialze the OSD render data. Called while initializing the graphics module. Initializes with normal rendering mode.
*
* @param  void    - Pointer to the variable for the function to return the current model.
* @return  STATUS  - Status of the operation.
*
*/
static void OSDRenderingMode_S3DInitSettings(void)
{
	int32_t i =0;
	OSDRenderingMode_GetLock();
	for (i=0; i < DAVINCI_PLANE_TYPE_INVALID; i++)
	{
		f_S3dSettings.mPlaneDisparityValues[i] = 0;
	}
	f_S3dSettings.mCurrentOSDRenderingModel = MODEL_INVALID;
	OSDRenderingMode_ReleaseLock();
}

/**
* Utility function to validate the DavinciDisparityConfig values for stereoscopic side by side mode.
*
* @param   mode    - Pointer to the DavinciDisparityConfig which needs to be verified.
* @return  BOOLEAN  - Returns TRUE  if a valid disparityconfig else FALSE
*
*/
static BOOLEAN OSDRenderingMode_S3DValidateDisparityConfig(DavinciDisparityConfig *config)
{
	int32_t i=0;

	if ((config == NULL ) ||
		(config->infoCount <= 0) ||(config->infoCount > DAVINCI_PLANE_TYPE_INVALID) )
	{
		return FALSE;
	}

	for (i = 0; i < config->infoCount; i++)
	{
		if ( (&config->disparityInfo[i] == NULL) ||
		     (config->disparityInfo[i].disparity > STEREO3D_MAX_HSHIFT_ALLOWED) ||
		     (config->disparityInfo[i].disparity < STEREO3D_MIN_HSHIFT_ALLOWED) )
		{
			return FALSE;
		}
	}

	return TRUE;
}
