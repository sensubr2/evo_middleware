/* ******************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : davinci_framegrabber.c
*  Description     : It contains back buffer capture related functions
*  Author          : sandeepkp@nds.com
*  Module/Component: Graphics
*  Date            : 08-08-2012
*********************************************************************************************/


/* General includes */
#include "ucos.h"
#include "type.h"

/* Graphics includes */
#include <blitter.h>
#include <common.h>
#include <surface.h>
#include "coretask.h"  /* For driver_sync_sem */
#include "davinciconfig.h"
#include "apitype.h"
#include "apigui.h"

#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "cdi_init.h"
#include "cdi_blitter.h"
#include "blit_init.h"

#include "davinciheap.h"
#include "davinci_compositor.h"
#include "davinciapi.h"
#include "davinci_framegrabber.h"

static FRAMEGRABBER_CALLBACK_FN f_RefreshTaskCB = NULL;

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
void APIDavinci_SetFrameGrabberCB(FRAMEGRABBER_CALLBACK_FN callback)
{

    DBG((CVR_FRQ, MOD_DV3,  " API_DavinciSetFrameGrabberCB Enter \n"));

    f_RefreshTaskCB = callback;

}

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
void FrameGrabber_RefreshTaskCB(void *pData)
{
    if(NULL != f_RefreshTaskCB)
    {
        f_RefreshTaskCB(pData);
    }
}

void  UpdateOperationArea(OperationArea* pOperationArea, DavinciRect* pInputRect,DavinciRect* pOutputRect)
{

        /* Rect dimensions of the dynamic memory canvas.*/
        pOperationArea->dstArea.position.x       = (pOutputRect->x);
        pOperationArea->dstArea.position.y       = (pOutputRect->y);
        pOperationArea->dstArea.dimension.width  = (pOutputRect->width);
        pOperationArea->dstArea.dimension.height = (pOutputRect->height);

        /* Rect dimensions of the Back buffer. */
        pOperationArea->src1Area.position.x       = (pInputRect->x);
        pOperationArea->src1Area.position.y       = (pInputRect->y);
        pOperationArea->src1Area.dimension.width  = (pInputRect->width);
        pOperationArea->src1Area.dimension.height = (pInputRect->height);
}

/*******************************************************************************
 *
 *  Function Name  : APIDavinci_GetBackBufferContent
 *  Description    : To blit"OSD + Stillplane" frame on a dynamic Canvas.
 *                   This method is applicable only for DV3 and CDI. Not for HDI.
 *
 *  Parameters[in] : InputRect - Backbuffer rectangle params.
 *  Parameters[in] : OutputRect - dimensions of a frame to be captured on a dynamic Canvas
 *  Parameters[in] : pDestinationCanvas - Dynamic Canvas pointer.
 *  Changes        : none
 *  Returns        : ERR_DAVINCI/ERR_DAVINCI_OK
 *
 ******************************************************************************/

int32_t APIDavinci_GetBackBufferContent(DavinciRect InputRect,DavinciRect OutputRect, DavinciCanvas *pDestinationCanvas)
{

    int32_t rc = ERR_DAVINCI;
    BlitterBufferEx dstPtrBuff = {0};
    BlitterOperation blitterOp = {0};
    OperationArea opArea = {{{0}}};
    BlitterCopyAreaOperation copyAreaOp = {{0}};
    BlitterResizeAreaOperation resizeAreaOperation = { {0} };
    int32_t blitterOperation;

    DBG((CVR_FRQ, MOD_DV3,  " GetBBufferContent Enter \n"));

    if (NULL != pDestinationCanvas)
    {

        Blitter_GetBlitBufferExFromCanvas(pDestinationCanvas,&dstPtrBuff);
        UpdateOperationArea(&opArea,&InputRect,&OutputRect);

        if ((InputRect.width == OutputRect.width ) && ( InputRect.height == OutputRect.height))
        {
            blitterOperation =  BLITTER_OPERATION_COPY_AREA;
            blitterOp.parameters = &copyAreaOp ;
        }
        else
        {
            blitterOperation =  BLITTER_OPERATION_RESIZE_AREA;
            blitterOp.parameters = &resizeAreaOperation ;
        }

        if((rc = blitter_populateOperations(init_getPointerToBackbuffEx(),NULL,&dstPtrBuff,&opArea,0, ALPHA_MAX, 0, blitterOperation ,&blitterOp)) == ERR_DAVINCI_OK)
        {
            rc = blitter_executeOperationList(&blitterOp, 1);
            if(rc != ERR_DAVINCI_OK)
            {
                rc = ERR_DAVINCI_NOT_SUPPORTED;
                DBG((CVR_ERR, MOD_DV3,  "Blit Failed \n"));

            }
             Blitter_ReleaseCanvas(pDestinationCanvas);
        }

    }/*if (NULL!=pDestinationCanvas) */
    return rc;
}

int32_t APIDavinci_GetBackBufferContentEx(DavinciRect InputRect,DavinciRect OutputRect, DavinciCanvas *pDestinationCanvas,uint32_t pixelformat, uint32_t bytesPerLine)
{

	int32_t rc = ERR_DAVINCI_OK;
	BlitterBufferEx dstPtrBuff = {0};
	OperationArea opArea = {{{0}}};
	BlitterResizeAndBlendAreaOperation blendResize = {{0}};
	int32_t blitterOperation;
	BlitterFillAreaOperation fillOperation = {{0}};
	BlitterCopyAreaOperation copyAreaOp = {{0}};
	BlitterResizeAreaOperation resizeAreaOperation = { {0} };
	BlitterOperation blitterOp[2] = {{0}} ;
	int32_t numOpAreas = 0;
	uint32_t blend_rule = 0;


	DBG((CVR_FRQ, MOD_DV3,  " GetBBufferContent Enter \n"));

   	 if (NULL != pDestinationCanvas)
	{

		Blitter_GetBlitBufferExFromCanvas(pDestinationCanvas,&dstPtrBuff);
		UpdateOperationArea(&opArea,&InputRect,&OutputRect);
		dstPtrBuff.buffer.bitmap.pixelFormat  = pixelformat;
		dstPtrBuff.buffer.bitmap.numBytesPerLine = bytesPerLine;


		if (pixelformat == PIXEL_FORMAT_RGB_565_PACKED)
		{
		    blitterOperation =  BLITTER_OPERATION_FILL_AREA;
		    blitterOp[numOpAreas].parameters = &fillOperation ;
		    if((rc = blitter_populateOperations(NULL,NULL,&dstPtrBuff,&opArea,0x00, ALPHA_MAX, 0, blitterOperation ,&blitterOp[numOpAreas])) != ERR_DAVINCI_OK)
			{
				DBG((CVR_ERR, MOD_DV3,  "Fill populateOperation Failed \n"));
			       return rc;
			}
		    numOpAreas++;

		    /*When checked in some platfroms normal Blitting doesn't work, due to some constraint in the drivers, so this is kept as a common operation,
			by trial and error method*/
		    blitterOperation =  BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;

		    blitterOp[numOpAreas].parameters = &blendResize ;
		    blend_rule = BLITTER_ALPHA_BLEND_SRC_OVER;

		}
		else
		{

		    if ((InputRect.width == OutputRect.width ) && ( InputRect.height == OutputRect.height))
		    {
		        blitterOperation =  BLITTER_OPERATION_COPY_AREA;
		        blitterOp[numOpAreas].parameters = &copyAreaOp ;
		    }
		    else
		    {
		        blitterOperation =  BLITTER_OPERATION_RESIZE_AREA;
		        blitterOp[numOpAreas].parameters = &resizeAreaOperation ;
		    }
		}


	    	if(rc == ERR_DAVINCI_OK)
		{
			if((rc = blitter_populateOperations(init_getPointerToBackbuffEx(),NULL,&dstPtrBuff,&opArea,0, ALPHA_MAX, blend_rule, blitterOperation ,&blitterOp[numOpAreas])) == ERR_DAVINCI_OK)
			{
			    numOpAreas ++;
				rc = blitter_executeOperationList(blitterOp, numOpAreas);
				if(rc != ERR_DAVINCI_OK)
				{
					rc = ERR_DAVINCI_NOT_SUPPORTED;
					DBG((CVR_ERR, MOD_DV3,  "Blit Failed \n"));
				}

				Blitter_ReleaseCanvas(pDestinationCanvas);
			}
			else
			{
				DBG((CVR_ERR, MOD_DV3,  "blitter_populateOperations Failed \n"));
			}
		}
	}/*if (NULL!=pDestinationCanvas) */
	else
	{
		DBG((CVR_ERR, MOD_DV3,  "pDestinationCanvas is NULL\n"));
		rc = ERR_DAVINCI_BADPARAM;
	}/*else (NULL!=pDestinationCanvas) */
	return rc;
}


