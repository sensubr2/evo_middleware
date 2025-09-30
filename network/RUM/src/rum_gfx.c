/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	: Remote Ui Manager
*  File Name           		: rum_gfx.c
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Call from GFX for Frame buffer updtaes (VNC for now)
*
*
******************************************************************************/

#include "rum_gfx.h"
#include "rum_common.h"

/******************************************************************************
 *  Function Name : RUM_GFX_SendFrameBufferUpdate
 *****************************************************************************/
 /*!
 *  \brief        : RUM_GFX_SendFrameBufferUpdate called by GFX to indicate Frame buffer is ready to be sent.
 *			 We do a post to RUM taks and inform protocol (VNC ) to send	
 *  \param[in]    : fbUpdateData  (all data that graphics can send as necessary for RFB). TO be mapped by client to its structures
 *  \param[in]   : data_len  
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_GFX_SendFrameBufferUpdate(void *fbUpdateData, uint32_t data_len)
{
	SYSTEM_STATUS ret_status = RUM_API_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_GFX_SendFrameBufferUpdate"));
	if (RUM_TASK_STATUS_OK != RUM_API_PostEventToRUM((uint32_t)RUM_EV_SEND_FRAME_UPDATE,fbUpdateData,data_len))
	{
		ret_status = RUM_API_STATUS_NOT_OK;
		RUM_DIAG_LOG_ERROR(("Unable to send message RUM_EV_SEND_FRAME_UPDATE "));
	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_GFX_FrameBufferParamChanged
 *****************************************************************************/
 /*!
 *  \brief        : RUM_GFX_FrameBufferParamChanged called by GFX to indicate FB parameters like resolution changed.
 			: This function is called by GFX and we will do a self post to process in our context. FB update parameters are then queried from
 			RUM task and then updated.
 *  \param[in]    : 
 *  \param[in]   :   
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS RUM_GFX_FrameBufferParamChanged(void)
{
	SYSTEM_STATUS ret_status = RUM_API_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_GFX_FrameBufferParamChanged"));
	if (RUM_TASK_STATUS_OK != RUM_API_PostEventToRUM((uint32_t)RUM_EV_FRAME_BUFFER_PARAM_CHANGE,NULL,0))
	{
		ret_status = RUM_API_STATUS_NOT_OK;
		RUM_DIAG_LOG_ERROR(("Unable to send message RUM_EV_FRAME_BUFFER_PARAM_CHANGE "));
	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_GFX_UpdateDirtyRect
 *****************************************************************************/
 /*!
 *  \brief        : RUM_GFX_UpdateDirtyRect called by GFX to indicate dirty rect	
 *  \param[in]    : dRect : retangles which are dirty
 *  \param[in]   :   data_len : total size of data being sent
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS RUM_GFX_UpdateDirtyRect(void *dRect, uint32_t data_len)
{
	SYSTEM_STATUS ret_status = RUM_API_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_GFX_FrameBufferParamChanged"));
	if (RUM_TASK_STATUS_OK != RUM_API_PostEventToRUM((uint32_t)RUM_EV_UPDATE_DIRTY_RECT,dRect,data_len))
	{
		ret_status = RUM_API_STATUS_NOT_OK;
		RUM_DIAG_LOG_ERROR(("Unable to send message RUM_EV_UPDATE_DIRTY_RECT "));
	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;

}







