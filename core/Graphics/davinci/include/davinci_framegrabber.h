

/*****************************************************************************
*  Copyright (c) 2012 NDS Technologies India
*
*  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Technologies India without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name 	    :  Evolution
*  Task/Module Name	    :  Graphics
*  File Name		    :  davinci_framegrabber.h
*  Author			    :  Sandeepkp
*  Description		    :  Function prototypes related to rdavinci_framegrabber.c
*
******************************************************************************/

#ifndef _DAVINCI_FRAMEGRABBER_H_
#define _DAVINCI_FRAMEGRABBER_H_

typedef STATUS(*FRAMEGRABBER_CALLBACK_FN)(void *pData);

/*******************************************************************************
 *
 *  Function Name  : APIDavinci_SetFrameGrabberCB
 *  Description    : To set/reset OSDRefreshTask callback
 * 			
 *  Parameters     : callback -  OSDRefreshTask callback
 *  Changes        : none
 *  Returns        : none
 *
 ******************************************************************************/
void APIDavinci_SetFrameGrabberCB(FRAMEGRABBER_CALLBACK_FN callback);

/*******************************************************************************
 *
 *  Function Name  : FrameGrabber_RefreshTaskCB
 *  Description    : To to call OSDRefreshTask callback
 * 			
 *  Parameters[in] : pData - Graphics data needed by OSDRefreshTask callback
 *  Changes        : none
 *  Returns        : none
 *
 ******************************************************************************/
void FrameGrabber_RefreshTaskCB(void *pData);

/*******************************************************************************
 *
 *  Function Name  : APIDavinci_GetBackBufferContent
 *  Description    : To blit"OSD + Stillplane" frame on a dynamic Canvas
 * 			
 *  Parameters[in] : InputRect - Backbuffer rectangle params.
 *  Parameters[in] : OutputRect - dimensions of a frame to be captured on a dynamic Canvas
 *  Parameters[in] : pDestinationCanvas - Dynamic Canvas pointer.
 *  Changes        : none
 *  Returns        : ERR_DAVINCI/ERR_DAVINCI_OK
 *
 ******************************************************************************/

int32_t APIDavinci_GetBackBufferContent(DavinciRect InputRect,DavinciRect OutputRect, DavinciCanvas *pDestinationCanvas);


/*******************************************************************************
 *
 *  Function Name  : APIDavinci_GetBackBufferContentEX
 *  Description    : To blit"OSD + Stillplane" frame on a dynamic Canvas
 * 			
 *  Parameters[in] : InputRect - Backbuffer rectangle params.
 *  Parameters[in] : OutputRect - dimensions of a frame to be captured on a dynamic Canvas
 *  Parameters[in] : pDestinationCanvas - Dynamic Canvas pointer.
 *  Parameters[in] : pixelformat - destination buffer pix format.
 				  <Here  pixelformat is overriding canvas pixel format and also actual pixel format of 
 				  canvas should be bigger or equal in size when compared with overridden pixel format >
 *  Parameters[in] :  bytesPerLine - destination buffer bytes per line
 *  Changes        : none
 *  Returns        : ERR_DAVINCI/ERR_DAVINCI_OK
 *
 ******************************************************************************/

int32_t APIDavinci_GetBackBufferContentEx(DavinciRect InputRect,DavinciRect OutputRect, DavinciCanvas *pDestinationCanvas,uint32_t pixelformat, uint32_t bytesPerLine);

/*******************************************************************************
 *
 *  Function Name  : UpdateOperationArea
 *  Description    : To update the operation area
 * 			
 *  Parameters[in] : pOperationArea - The operational area for the Blitter
 *  Parameters[in] : pInputRect - The dimension for input rectangle 
 *  Parameters[in] : pOutputRect - The dimension for output rectangle
 *  Changes        : none
 *  Returns        : 
 *
 ******************************************************************************/
void  UpdateOperationArea(OperationArea* pOperationArea, DavinciRect* pInputRect,DavinciRect* pOutputRect);

#endif

