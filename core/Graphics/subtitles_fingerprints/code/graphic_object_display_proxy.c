/* ***************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       subtitle.c
 * Author          :       XXX
 * Creation Date   :       10/5/2010
 * Description     :       This file includes all function prototypes of subtitle feature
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
#include "coretask.h"
#include "apievent.h"
#include "davinciheap.h"

static int32_t postDisplayMsgToApp(GraphicObject *graphicObject);
static int32_t postRemoveMsgToApp(GraphicObject *graphicObject);

/* Display specific functions */
int32_t displaySubtitleGraphicObject(TAG goTag)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    GraphicObject *graphicObject = NULL;
    DBG((CVR_FRQ, MOD_STT,  "displaySubtitleGraphicObject Enter \n"));
    graphicObject = getGraphicObject(goTag);
    if (graphicObject == NULL)
    {
        DBG((CVR_ERR, MOD_STT,  "displaySubtitleGraphicObject Exit_1 errorCode =%x\n",ERR_DAVINCI_BADPARAM));
        return ERR_DAVINCI_BADPARAM;
    }
    if (graphicObjectRenderMode == GRAPHIC_OBJECT_RENDER_MODE_MANUAL)
    {
        /* Subtitle display through application */
        errorCode = postDisplayMsgToApp(graphicObject);
    }
    else
    {
        /* Graphics to display subtitles */
        errorCode = GOPS_RenderGraphicObject(graphicObject);
    }
    DBG((CVR_FRQ, MOD_STT,  "displaySubtitleGraphicObject Exit_2 errorCode =%x\n",errorCode));
    return errorCode;
}

static int32_t postDisplayMsgToApp(GraphicObject *graphicObject)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    PL_GRAPHIC_OBJECT_DISPLAY payload = {0};
    DBG((CVR_FRQ, MOD_STT,  "postDisplayMsgToApp Enter \n"));
    DBG((CVR_FRQ, MOD_STT,  "EV_GRAPHIC_OBJECT_DISPLAY Msg sent to App \n"));
    graphicObject->state = GRAPHIC_OBJECT_MANUAL_DISPLAYED;
    payload.go_tag = (TAG)graphicObject->graphicObjectTag;
    payload.go_type = SUBTITLE_CANVAS; /* EPG-E understands only SUBTITLE_CANVAS */
    errorCode = OSQEasyPost(&payload, sizeof(PL_GRAPHIC_OBJECT_DISPLAY), APP_EV_QUEUE,
                    SUB_TASK, APP_TASK, EV_GRAPHIC_OBJECT_DISPLAY);
    DBG((CVR_FRQ, MOD_STT,  "postDisplayMsgToApp Exit errorCode = %x\n",errorCode));
    return errorCode;
}

int32_t fillSubtitleGraphicObject(TAG goTag, uint32_t colour)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    GraphicObject *graphicObject = NULL;
    int32_t canvasWidth = 0;
    int32_t canvasHeight = 0;

    DBG((CVR_FRQ, MOD_STT,  "fillSubtitleGraphicObject Enter \n"));
    graphicObject = getGraphicObject(goTag);
    if ( graphicObject == NULL )
    {
        DBG((CVR_ERR, MOD_STT,  "fillSubtitleGraphicObject Exit_1 goTag = %X errorCode =%x\n", goTag, ERR_DAVINCI_BADPARAM));
        return ERR_DAVINCI_BADPARAM;
    }
    DBG((CVR_FRQ, MOD_STT,  "fill :: graphicObject = %x canvas =%x \n",graphicObject , graphicObject->canvas));
    errorCode = daVinci3_SetBrushColorARGB(LGClientID, (hDavinciCanvas)graphicObject->canvas,colour);
    errorCode |= daVinci3_GetRealCanvasDimensions(LGClientID, (hDavinciCanvas)graphicObject->canvas, &canvasWidth, &canvasHeight);
    errorCode |= daVinci3_FillRect(LGClientID, (hDavinciCanvas)graphicObject->canvas, 0, 0, canvasWidth, canvasHeight); 
    DBG((CVR_FRQ, MOD_STT,  "fillSubtitleGraphicObject Exit_2 errorCode = %x\n",errorCode));
    return errorCode ;
}

/* Clear the subtiltle area if subtitle is in DISPLAYED STATE and destroy the Graphic object*/
int32_t clearAndDestroySubtitleGraphicObject(GraphicObject *graphicObject)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    DBG((CVR_FRQ, MOD_STT,  "clearAndDestroySubtitleGraphicObject Enter \n"));
    switch (graphicObject->state)
    {
        case GRAPHIC_OBJECT_MANUAL_DISPLAYED:
        {
            DBG((CVR_FRQ, MOD_STT,  "GRAPHIC_OBJECT_MANUAL_DISPLAYED:: graphicObject =%x graphicObject->canvas = %x\n",graphicObject ,graphicObject->canvas ));
            errorCode = postRemoveMsgToApp(graphicObject);
			DBG((CVR_FRQ, MOD_STT,  "GRAPHIC_OBJECT_MANUAL_DISPLAYED:: MSG Posted errorCode =%x\n",errorCode));
            break;
        }
        case GRAPHIC_OBJECT_AUTO_DISPLAYED:             
        {
            /* object is displayed by Graphics clear the object */
            DBG((CVR_FRQ, MOD_STT,  "GRAPHIC_OBJECT_AUTO_DISPLAYED:: graphicObject =%x graphicObject->canvas = %x\n",graphicObject ,graphicObject->canvas ));
            GOPS_ClearGraphicObject(graphicObject);
            errorCode = daVinci3_DestroyCanvas(LGClientID, (hDavinciCanvas)&graphicObject->canvas);
			DBG((CVR_FRQ, MOD_STT, "GRAPHIC_OBJECT_AUTO_DISPLAYED :: daVinci3_DestroyCanvas errorCode =%x\n ",errorCode));
			errorCode = daVinci3_DestroyPlane(LGClientID, graphicObject->planeID);
			DBG((CVR_FRQ, MOD_STT, "GRAPHIC_OBJECT_AUTO_DISPLAYED :: daVinci3_DestroyPlane errorCode =%x\n ",errorCode));
            DBG((CVR_FRQ, MOD_STT,  "GRAPHIC_OBJECT_AUTO_DISPLAYED destroy exit \n"));
            break;
        }
		case GRAPHIC_OBJECT_HIDDEN:     
        case GRAPHIC_OBJECT_CREATED:
        {
            /* Destroy the canvas */
            DBG((CVR_FRQ, MOD_STT,  "GRAPHIC_OBJECT_CREATED ::graphicObject =%x graphicObject->canvas = %x\n",graphicObject ,graphicObject->canvas));
            errorCode = daVinci3_DestroyCanvas(LGClientID, (hDavinciCanvas)&graphicObject->canvas);
			DBG((CVR_FRQ, MOD_STT, "GRAPHIC_OBJECT_HIDDEN||GRAPHIC_OBJECT_CREATED :: daVinci3_DestroyCanvas errorCode =%x\n ",errorCode));
			errorCode = daVinci3_DestroyPlane(LGClientID, graphicObject->planeID);
			DBG((CVR_FRQ, MOD_STT, "GRAPHIC_OBJECT_HIDDEN||GRAPHIC_OBJECT_CREATED :: daVinci3_DestroyPlane errorCode =%x\n ",errorCode));
            break ;
        }
        case GRAPHIC_OBJECT_DESTROYED:
        {
            /* Destroy the canvas */
            DBG((CVR_FRQ, MOD_STT,  "GRAPHIC_OBJECT_DESTROYED ::Alarm!!!! Not Expected \n"));
            break ;
        }
    }
    if(graphicObject->data.st.palette != NULL)
    {
        daVinciHEAP_free((void*)graphicObject->data.st.palette);
    }
    DBG((CVR_FRQ, MOD_STT,  "clearAndDestroySubtitleGraphicObject Exit errorCode = %x \n",errorCode));
    return errorCode;
}

static int32_t postRemoveMsgToApp(GraphicObject *graphicObject)
{
    int32_t errorCode = ERR_DAVINCI_OK ;
    DBG((CVR_FRQ, MOD_STT,  "postRemoveMsgToApp Enter \n"));
    if (graphicObject->owner == GRAPHIC_OBJECT_OWENER_APP)
    {
        PL_GRAPHIC_OBJECT_REMOVE payload = {0};

        DBG((CVR_FRQ, MOD_STT,  "postRemoveMsgToApp :: PL_GRAPHIC_OBJECT_REMOVE to application \n"));
        /* display message is consumed so send remove message Aplication will take care
        to destroy the canvas*/
        payload.go_tag = (TAG)graphicObject->graphicObjectTag;
        errorCode = OSQEasyPost(&payload, sizeof(PL_GRAPHIC_OBJECT_REMOVE), APP_EV_QUEUE,
                                 SUB_TASK, APP_TASK, EV_GRAPHIC_OBJECT_REMOVE);
		errorCode = daVinci3_DestroyPlane(LGClientID, graphicObject->planeID);
    }
    else
    {
        DBG((CVR_FRQ, MOD_STT, "postRemoveMsgToApp:: Destroyed canas since it is in Graphics scope \n"));
        /* destroy the object since display message is not yet consumed */
        errorCode = daVinci3_DestroyCanvas(LGClientID, (hDavinciCanvas)&graphicObject->canvas);
		errorCode = daVinci3_DestroyPlane(LGClientID, graphicObject->planeID);
    }
    DBG((CVR_FRQ, MOD_STT,  "postRemoveMsgToApp Exit errorCode = %x \n",errorCode));
    return errorCode ;
}


