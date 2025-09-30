/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     		: Evolution
*  Task/Module Name 		: Remote UI Manager
*  File Name        		: rum._gfxh
*  Author           		: Sujit P
*  Originated       		:
*
*  Description      		:  Interface to gfx (to be used in future if Frame buffer updates supported.) 
*
******************************************************************************/

#ifndef __INC_GFX_RUM__
#define __INC_GFX_RUM__

#include "rum.h"


/*!
 *  \brief        : Structure for FB update response from GFX. 
 */
typedef struct RUM_GFX_FBUpdate_Resp_Tag{
	uint32_t fb_update_request_id;
	uint32_t fb_update_status;
}RUM_GFX_FBUpdate_Resp;

typedef struct RUM_GFX_FB_Rect_tag
{
	uint32_t x;     /* starting co-ordinate x */
	uint32_t y;     /* Starting co-ordinate y */
	uint32_t height;   /* Height of the rectangle */
	uint32_t width;    /* Width of the rectangle */
}RUM_GFX_FB_Rect;

typedef struct RUM_GFX_FB_DirtyRect_tag
{
	uint32_t	 numDirty; /*Num rectangles*/
	RUM_GFX_FB_Rect * dirtyRect;
}RUM_GFX_FB_DirtyRect;


/******************************************************************************
 *  Function Name : RUM_GFX_SendFrameBufferUpdate
 *****************************************************************************/
 /*!
 *  \brief        : RUM_GFX_SendFrameBufferUpdate called by GFX to indicate FB is reay to be sent.
 *			 We do a post to RUM taks and inform protocol (VNC ) to send	
 *  \param[in]    : fbUpdateData  (all data that graphics can send as necessary for RFB). TO be mapped by client to its structures
 *				Should contain RUM_FBUpdate_Resp as we need to know for which request id the response is, and its status.
 *  \param[in]   : data_len  
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_GFX_SendFrameBufferUpdate(void *fbUpdateData, uint32_t data_len);

/******************************************************************************
 *  Function Name : RUM_GFX_FrameBufferParamChanged
 *****************************************************************************/
 /*!
 *  \brief        : RUM_GFX_SendFrameBufferUpdate called by GFX to indicate FB parameters like resolution changed	
 *  \param[in]    : 
 *  \param[in]   :   
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS RUM_GFX_FrameBufferParamChanged(void);

/******************************************************************************
 *  Function Name : RUM_GFX_UpdateDirtyRect
 *****************************************************************************/
 /*!
 *  \brief        : RUM_GFX_UpdateDirtyRect called by GFX to indicate dirty rect	
 *  \param[in]    : 
 *  \param[in]   :   
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS RUM_GFX_UpdateDirtyRect(void *dRect, uint32_t data_len);

#endif

