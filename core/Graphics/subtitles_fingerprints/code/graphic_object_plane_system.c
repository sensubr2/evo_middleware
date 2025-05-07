/****************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       graphic_object_plane_system.c
 * Author          :       Sanjeev
 * Creation Date   :       08/10/2010
 * Description     :       It is responsible for display and clearing 
 *                         of graphic objects on GRaphic object plane
 *
 ************************************************************************** */
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "ucos.h"
#include "graphicobject.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "genutil.h"
#include "davinciglob.h"
static 
int32_t fillOverlappedBlock(hDavinciCanvas canvas, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, int16_t dx, int16_t dy);
static 
int32_t fillMovedBlock(hDavinciCanvas canvas, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, int16_t dx, int16_t dy);

int32_t GOPS_RenderGraphicObject(GraphicObject *graphicObject) 
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
	DBG((CVR_FRQ, MOD_STT,  "GOPS_RenderGraphicObject Enter \n"));
    errorCode = daVinci3_SetVisibility(LGClientID, graphicObject->planeID, TRUE);
    graphicObject->state = GRAPHIC_OBJECT_AUTO_DISPLAYED;
	DBG((CVR_FRQ, MOD_STT,  "GOPS_RenderGraphicObject Exit errorCode = %d \n",errorCode));
	return errorCode;
}

void GOPS_ClearGraphicObject(GraphicObject *graphicObject) 
{
    DBG((CVR_FRQ, MOD_STT,  "GOPS_ClearGraphicObject Enter \n"));
    daVinci3_SetVisibility(LGClientID, graphicObject->planeID, FALSE);
    graphicObject->state = GRAPHIC_OBJECT_DESTROYED;  
	DBG((CVR_FRQ, MOD_STT,  "GOPS_ClearGraphicObject Exit \n"));
}

int32_t GOPS_RePositionGraphicObject(TAG goTag, uint16_t dx, uint16_t dy)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    GraphicObject *graphicObject = NULL;

    DBG((CVR_FRQ, MOD_STT,  "GOPS_RePositionGraphicObject Enter : goTag[%X]  new position(x,y) = (%u, %u)\n", goTag, dx, dy));

    graphicObject = getGraphicObject(goTag);
    if ( graphicObject == NULL )
    {
        DBG((CVR_ERR, MOD_STT, "GOPS_RePositionGraphicObject: Exit, Invalid graphicObject: errorCode =%x, goTag[%X]\n", ERR_DAVINCI_BADPARAM, goTag));
        return errorCode;
    }
    DBG((CVR_FRQ, MOD_STT,  "GOPS_RePositionGraphicObject :: graphicObject = %x canvas =%x goTag[%X] \n",graphicObject , graphicObject->canvas, goTag));

    errorCode = daVinci3_SetPosition(LGClientID, graphicObject->planeID, dx, dy);

    DBG((CVR_FRQ, MOD_STT,  "GOPS_RePositionGraphicObject Exit errorCode = %d goTag[%X]\n",errorCode, goTag));

    return errorCode;
}

int32_t GOPS_MoveBlockWithInObjectAndFillColor(TAG goTag, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, int16_t dx, int16_t dy, uint32_t color)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    GraphicObject *graphicObject = NULL;
    hDavinciCanvas canvas = NULL;

    DBG((CVR_FRQ, MOD_STT, "GOPS_MoveBlockWithInObjectAndFillColor Enter, goTag[%X], move area[(%d, %d) (%d X %d)] to (%d, %d) color %X \n", goTag, sx, sy, sw, sh, dx, dy, color));
    if((sw == 0) || (sh == 0))
    {
        DBG((CVR_ERR, MOD_STT, "GOPS_MoveBlockWithInObjectAndFillColor: Wrong input Parameters \n"));
        return errorCode;    
    }	
    graphicObject = getGraphicObject(goTag);
    if ( graphicObject == NULL )
    {
        DBG((CVR_ERR, MOD_STT, "GOPS_MoveBlockWithInObjectAndFillColor: Exit, Invalid graphicObject: errorCode =%x\n", ERR_DAVINCI_BADPARAM));
        return errorCode;
    }
    DBG((CVR_FRQ, MOD_STT,  "GOPS_MoveBlockWithInObjectAndFillColor :: graphicObject = %x canvas =%x \n",graphicObject , graphicObject->canvas));
    canvas = (hDavinciCanvas)graphicObject->canvas;
    if(canvas != NULL)
    {
        errorCode = daVinci3_Blit(LGClientID,
                                    canvas, dx, dy, (dx + sw -1), (dy + sh - 1),
                                    canvas, sx, sy, (sx + sw -1), (sy + sh - 1),
                                    0, BLITMODE_NO_TRANSPARENT);
        if(errorCode == ERR_DAVINCI_OK)/*Block has been moved*/
        {
            errorCode = fillMovedBlock(canvas, sx, sy, sw, sh, dx, dy); /*Fill given color in moved block*/
        }
        else
        {
            DBG((CVR_ERR, MOD_STT, "GOPS_MoveBlockWithInObjectAndFillColor: , Blit failed errorCode =%x\n", errorCode));
        }    
    }
    DBG((CVR_FRQ, MOD_STT, "GOPS_MoveBlockWithInObjectAndFillColor Exit, goTag[%X], errorCode = %x\n", goTag, errorCode));
    return errorCode ;
}

int32_t GOPS_FillRectInGraphicObject(TAG goTag, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, uint32_t color)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    GraphicObject *graphicObject = NULL;
    hDavinciCanvas canvas;
    
    DBG((CVR_FRQ, MOD_STT,  "GOPS_FillRectInGraphicObject Enter, goTag[%X], fill area[(%d, %d) (%d X %d)] with argb[%X] \n", goTag, sx, sy, sw, sh, color));
    graphicObject = getGraphicObject(goTag);
    if ( graphicObject == NULL )
    {
        DBG((CVR_ERR, MOD_STT,  " GOPS_FillRectInGraphicObject: Exit, Invalid graphicObject: errorCode =%x\n",ERR_DAVINCI_BADPARAM));
        return errorCode;
    }
    DBG((CVR_FRQ, MOD_STT,  "GOPS_FillRectInGraphicObject: graphicObject = %x canvas = %x \n",graphicObject , graphicObject->canvas));
    canvas = (hDavinciCanvas)graphicObject->canvas;
    if(canvas != NULL)
    {
        errorCode = daVinci3_SetBrushColorARGB(LGClientID, canvas, color);
        if(errorCode == ERR_DAVINCI_OK)
        {
            errorCode = daVinci3_FillRect(LGClientID, canvas, sx, sy, sw, sh);
        }
    }
    DBG((CVR_FRQ, MOD_STT,  "GOPS_FillRectInGraphicObject: Exit, goTag[%X], errorCode = %x\n", goTag, errorCode));
    return errorCode ;
}

int32_t GOPS_HideSutitleObject(TAG goTag)
{
    int32_t errorCode = ERR_DAVINCI_OK;
    GraphicObject *graphicObject = NULL;
    DBG((CVR_FRQ, MOD_STT,  " GOPS_HideSutitleObject Enter \n"));
    graphicObject = getGraphicObject(goTag);
    if ( graphicObject == NULL )
    {
        DBG((CVR_ERR, MOD_STT,  " GOPS_HideSutitleObject: Exit, Invalid graphicObject: errorCode =%x\n",ERR_DAVINCI_BADPARAM));
        return ERR_DAVINCI_BADPARAM;
    }
    if(graphicObject->state == GRAPHIC_OBJECT_AUTO_DISPLAYED)
    {
        DBG((CVR_FRQ, MOD_STT,  "Destroy graphicObject = %x canvas =%x \n", graphicObject, graphicObject->canvas));
        graphicObject->state = GRAPHIC_OBJECT_HIDDEN;  	
    	DBG((CVR_FRQ, MOD_STT,  "Refresh triggered by GOPS_HideSutitleObject \n"));
        daVinci3_SetVisibility(LGClientID, graphicObject->planeID, FALSE);     
    }
    else
    {
        graphicObject->state = GRAPHIC_OBJECT_HIDDEN;  
    }
    DBG((CVR_FRQ, MOD_STT,  " GOPS_HideSutitleObject Exit \n"));
    return errorCode ;
}

static 
int32_t fillMovedBlock(hDavinciCanvas canvas, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, int16_t dx, int16_t dy)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    DavinciRect srcRect1 = {0};
    DavinciRect srcRect2 = {0};    
	DBG((CVR_FRQ, MOD_STT,  " fillMovedBlock Enter \n"));
    if((canvas == NULL) || (sh == 0) || (sw == 0))
    {
        DBG((CVR_ERR, MOD_STT,  " fillMovedBlock Wrong Input Params \n"));
        return errorCode;
    }	
	srcRect1.x = sx;
	srcRect1.y = sy;
	srcRect2.x = dx;
	srcRect2.y = dy;
	srcRect2.width = srcRect1.width = sw;
	srcRect2.height = srcRect1.height = sh;
    if(GenUtil_AreRectanglesIntersecting(srcRect1, srcRect2) == TRUE)
    {
        errorCode = fillOverlappedBlock(canvas, sx, sy, sw, sh, dx, dy);
    }
    else
    {
        errorCode = daVinci3_FillRect(LGClientID, canvas, sx, sy, sw, sh);
    }
    if(errorCode != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_STT, "fillMovedBlock: , fill Rect failed errorCode = %x\n", errorCode));
    }
	DBG((CVR_FRQ, MOD_STT,  " fillMovedBlock Exit errorCode = %x \n",errorCode));
    return errorCode;
}

static 
int32_t fillOverlappedBlock(hDavinciCanvas canvas, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, int16_t dx, int16_t dy)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    DavinciRect fillRect = {0};
	DBG((CVR_FRQ, MOD_STT,  " fillOverlappedBlock Enter \n"));
	if(sx != dx)
	{
		fillRect.x = (sx > dx) ? (dx + sw) : sx;
		fillRect.y = sy;
		fillRect.width = (sx > dx)? (sx - dx) : (dx - sx);
		fillRect.height = sh;
        errorCode = daVinci3_FillRect(LGClientID, canvas, fillRect.x, fillRect.y, fillRect.width, fillRect.height);
	}
	if(sy != dy)
	{
		fillRect.x = (sx > dx) ? sx : dx;
		fillRect.width = sw - ((sx > dx)?(sx - dx):(dx - sx));
		fillRect.y = (sy > dy) ? (dy + sh) : sy;
		fillRect.height = (sy > dy)? (sy - dy) : (dy - sy);    		
        errorCode = daVinci3_FillRect(LGClientID, canvas, fillRect.x, fillRect.y, fillRect.width, fillRect.height);
	}
	DBG((CVR_FRQ, MOD_STT,  " fillOverlappedBlock Exit errorCode = %x \n",errorCode));
    return errorCode;
}

