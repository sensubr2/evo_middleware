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
 * File Name       :       graphic_object_factory.c
 * Author          :       Sanjeev
 * Creation Date   :       08/10/2010
 * Description     :       It is responsible for create/destroy of Graphic object
 *
 ************************************************************************** */
#include <stdio.h>  /*For sprintf */
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "ucos.h"
#include "graphicobject.h"
#include "davinciheap.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "string.h"
#include "genutil.h"
#include "dal_init.h"
#include "plane.h"
#include "davinciapi_type.h"


#define SUBT_PLANE "ST"
#define SUBTITLE_IN_FULLSCREEN (getViewportWindowWidth() == osdresolution_getInputScreenWidth() && getViewportWindowHeight() == (osdresolution_getInputScreenHeight()-4))
/* Macro to check whether subtitle needs to be shown in PIG window*/
#define IS_SUBTITLE_IN_PIG_WINDOW ((isVideoWindowSet() && isVideoplaneEnabled() && !SUBTITLE_IN_FULLSCREEN)? TRUE: FALSE)

static uint32_t subtitlePlaneTag = FREE_SLOT_IDENTIFIER;

static GraphicObject *getFreeGraphicObjectSlot(void);
static uint32_t generateGraphicObjectTag(void);
static int32_t prepareSubtitleSlot(GraphicObject *graphicObjSlot, SubtitleObject *subtitleObjectData ,TAG *goTag);
static int32_t updateSubtitleGraphicObjectPalette( SubtitleObject *subtitleObjectData, GraphicObject *graphicObjSlot);
static void initSubtitleGraphicObjectStateProperties( SubtitleObject *subtitleObjectData ,GraphicObject *graphicObject);
static void initSubtitleGraphicObjectBitMapProperties( SubtitleObject *subtitleObjectData ,GraphicObject *graphicObject);
static void initSubtitleGraphicObjectStateProperties( SubtitleObject *subtitleObjectData ,GraphicObject *graphicObject);
static uint32_t createSubtitlePlaneAndCanvas(GraphicObject *graphicObjSlot);
static void updateSubtitleOutPutWindow(DavinciRect *stOutputWindow, GraphicObject *graphicObjectData);
static void adjustSubtitleOutPutWindow(DavinciRect *outPutWindow, GraphicObject *graphicObjSlot);
static void updateSubtitleObjectDestRect(DavinciRect *destRect,GenUtilProportionateRect *currentResolutionRect);
static int32_t computeSubtitleProportionateRect(GenUtilProportionateRect *proportionateRect);
static void getSubtitleObjectRenderResolution(GenUtilProportionateRect *currentResolutionRect);
static void getSubtitleInputRectAndResolution(GenUtilProportionateRect *currentResolutionRect,GraphicObject *graphicObjectData);
static uint32_t generateSubtitlePlaneTag(void);

int32_t createSubtitleGraphicObject(SubtitleObject *subtitleObjectData, TAG *goTag)
{
    int32_t errorCode = ERR_DAVINCI_FAILED;
    GraphicObject *graphicObjSlot = NULL;
    DBG((CVR_FRQ, MOD_STT,  "createSubtitleGraphicObject Enter \n"));
    /* Obtain a Free Graphic object slot */    
    graphicObjSlot = getFreeGraphicObjectSlot();
    if (graphicObjSlot == NULL)
    {       
        DBG((CVR_ERR, MOD_STT,  "createSubtitleGraphicObject Exit_1 errorCode =%x\n",ERR_DAVINCI_FAILED));
        return ERR_DAVINCI_FAILED;
    }
    errorCode = prepareSubtitleSlot(graphicObjSlot ,subtitleObjectData,goTag);
    DBG((CVR_FRQ, MOD_STT,  "createSubtitleGraphicObject Exit_2 errorCode =%x\n",errorCode));
    return errorCode;
}

static int32_t prepareSubtitleSlot(GraphicObject *graphicObjSlot, SubtitleObject *subtitleObjectData ,TAG *goTag)
{
    int32_t errorCode = ERR_DAVINCI_FAILED;

    DBG((CVR_FRQ, MOD_STT,  "prepareSubtitleSlot Enter \n"));
    errorCode = updateSubtitleGraphicObjectPalette(subtitleObjectData,graphicObjSlot);
    if (errorCode != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_STT,  "prepareSubtitleSlot Exit_1 errorCode = %x\n",errorCode));
        return errorCode;
    }
    initSubtitleGraphicObjectBitMapProperties(subtitleObjectData, graphicObjSlot);
    initSubtitleGraphicObjectStateProperties(subtitleObjectData, graphicObjSlot);
    /* All data is correct and updated , mark object as occupied */
    graphicObjSlot->objectOccupied = TRUE;
    graphicObjSlot->zOrder = subtitleObjectData->zOrder;

    errorCode = createSubtitlePlaneAndCanvas(graphicObjSlot);
    if(errorCode != ERR_DAVINCI_OK)
    {
        /* Clear up subtitle object since plane or canvas could not be created */
        if(graphicObjSlot->data.st.palette != NULL)
        {
            daVinciHEAP_free((void*)graphicObjSlot->data.st.palette);
        }
        memset((void*)graphicObjSlot, 0, sizeof(GraphicObject));
        DBG((CVR_ERR, MOD_STT, "prepareSubtitleSlot Exit_2 errorCode = %x\n",errorCode));
        return errorCode;
    }
    else
    {
        DBG((CVR_FRQ, MOD_STT,  "create subtitle graphicObjSlot = %x graphicObjSlot->canvas = %x graphicObjSlot->planeID =%x \n",graphicObjSlot,graphicObjSlot->canvas,graphicObjSlot->planeID));
        *goTag = (TAG)graphicObjSlot->graphicObjectTag;
        DBG((CVR_FRQ, MOD_STT,  "prepareSubtitleSlot Exit_3 goTag = %X errorCode = %x\n",*goTag, errorCode));
        return errorCode;
    }
}

static uint32_t createSubtitlePlaneAndCanvas(GraphicObject *graphicObjSlot)
{
    DavinciPlaneParams subtitleplaneParams = {0};
    char subtitlePlaneName[10] = {0};
    int32_t errorCode = ERR_DAVINCI_FAILED;

    DBG((CVR_FRQ, MOD_STT,  "createSubtitlePlaneAndCanvas Enter \n"));
    /* Create a Unieque subtitle plane and canvas over the same plane*/
    sprintf(subtitlePlaneName, "%s%u", SUBT_PLANE, generateSubtitlePlaneTag());

    subtitleplaneParams.name = (uint8_t*)subtitlePlaneName;
    subtitleplaneParams.appID = (void*)DAVINCI_APP_ID_SUBTITLE;
    subtitleplaneParams.size.width = graphicObjSlot->data.st.width;
    subtitleplaneParams.size.height = graphicObjSlot->data.st.height;
    subtitleplaneParams.zOrder = graphicObjSlot->data.st.zOrder;
    subtitleplaneParams.inputWindow.x = 0;
    subtitleplaneParams.inputWindow.y = 0;
    subtitleplaneParams.inputWindow.width = graphicObjSlot->data.st.width;
    subtitleplaneParams.inputWindow.height = graphicObjSlot->data.st.height;
    updateSubtitleOutPutWindow(&subtitleplaneParams.outputWindow , graphicObjSlot);
    adjustSubtitleOutPutWindow(&subtitleplaneParams.outputWindow , graphicObjSlot);
    subtitleplaneParams.visible = FALSE;
    subtitleplaneParams.globalAlpha = ALPHA_MAX;
    subtitleplaneParams.type = PLANE_TYPE_SURFACE;
    subtitleplaneParams.color = 0x00;
    subtitleplaneParams.compositionMode = COMPOSITION_MODE_NA;

    errorCode = daVinci3_CreatePlane(LGClientID, &subtitleplaneParams, &graphicObjSlot->planeID);
    if (errorCode != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_STT,  "createSubtitlePlaneAndCanvas CreatePlane failed errorCode = %x\n",errorCode));
        return errorCode;
    }
    errorCode = daVinci3_CreateCanvas( LGClientID, (char*)subtitlePlaneName,0,0,graphicObjSlot->data.st.width, graphicObjSlot->data.st.height,(hDavinciCanvas*)&graphicObjSlot->canvas);
    if ( errorCode != ERR_DAVINCI_OK)
    {
        daVinci3_DestroyPlane(LGClientID, graphicObjSlot->planeID);
        DBG((CVR_ERR, MOD_STT,  "createSubtitlePlaneAndCanvas CreateCanvas failed errorCode = %x\n",errorCode));
        return errorCode;
    }
    DBG((CVR_FRQ, MOD_STT,  "createSubtitlePlaneAndCanvas Exit errorCode = %x\n",errorCode));
    return errorCode;
}

static int32_t updateSubtitleGraphicObjectPalette( SubtitleObject *subtitleObjectData ,GraphicObject *graphicObjSlot)
{
    OSDYUVCOLOUR *palette = NULL ;
    uint32_t palletSize = 0;
    uint32_t osdformat = 0;
    int32_t errorCode = ERR_DAVINCI_OK;
    DBG((CVR_FRQ, MOD_STT,  "updateSubtitleGraphicObjectPalette Enter \n"));

    /* Client will pass palette for bitmap subtitle and can ignore for Text */
    palletSize = (subtitleObjectData->num_colours * sizeof(OSDYUVCOLOUR));
    if (palletSize > 1) /* Atleast we need two colors for Bitmaps */
    {
        /* Pallet is passed by application */
        palette = (OSDYUVCOLOUR*)daVinciHEAP_allocate(palletSize , DAVINCI_HEAP_USER_SUBTITLE);
        if (palette == NULL)
        {
            DBG((CVR_ERR, MOD_STT,  "updateSubtitleGraphicObjectPalette Exit_1 errorCode = %x \n",ERR_DAVINCI_NOMEM));
            return ERR_DAVINCI_NOMEM;
        }
        memcpy((void*)palette , (void*)subtitleObjectData->palette , palletSize);
        cdi_getosdformat(&osdformat);
        if (osdformat == ARGB_1555)
        {
            uint32_t noColors = subtitleObjectData->num_colours;
            /* Convert all alpha (transp) values below 32 to zero */
            while (noColors)
            {
                if (palette[noColors-1].transp < 32)
                palette[noColors-1].transp = 0;
                noColors--;
            }
        }
    }
    memcpy(&(graphicObjSlot->data.st),subtitleObjectData,sizeof(SubtitleObject));
    graphicObjSlot->data.st.palette = palette;
    DBG((CVR_FRQ, MOD_STT,  "updateSubtitleGraphicObjectPalette Exit errorCode_2 = %x \n",errorCode));
    return errorCode;
}

static void initSubtitleGraphicObjectBitMapProperties( SubtitleObject *subtitleObjectData ,GraphicObject *graphicObject)
{
    DBG((CVR_FRQ, MOD_STT,  "updateSubtitleGraphicObjectDetails Enter \n"));
    /* Update Graphic object properties */
    graphicObject->properties.bits_per_pixel = BPP8; 
    graphicObject->properties.num_colours = subtitleObjectData->num_colours;
    graphicObject->properties.num_bitmaps = 1; /* fixed at 1 bitmap for now */
    graphicObject->properties.period_ms = 0; /* unused when 1 bitmap */
    DBG((CVR_FRQ, MOD_STT,   "updateSubtitleGraphicObjectDetails Exit\n"));
}

static void initSubtitleGraphicObjectStateProperties( SubtitleObject *subtitleObjectData ,GraphicObject *graphicObject)
{
    DBG((CVR_FRQ, MOD_STT,  "updateSubtitleGraphicObjectDetails Enter \n"));
    graphicObject->type = SUBTITLE;
    /* Get graphic object Tag */
    graphicObject->graphicObjectTag = generateGraphicObjectTag(); 
    graphicObject->state = GRAPHIC_OBJECT_CREATED;
    graphicObject->owner = GRAPHIC_OBJECT_OWENER_GRAPHICS;
    DBG((CVR_FRQ, MOD_STT,   "updateSubtitleGraphicObjectDetails Exit\n"));
}


static GraphicObject *getFreeGraphicObjectSlot(void)
{
    GraphicObject *freeGraphicObj = NULL;    
    uint32_t cnt = 0;
    DBG((CVR_FRQ, MOD_STT,  "getFreeGraphicObjectSlot Enter \n"));
    for (cnt = 0; cnt < MAX_GRAPHIC_OBJECTS_ALLOWED; cnt++ )
    {
        if (graphicObjectList[cnt].objectOccupied == FALSE)
        {
            freeGraphicObj = &graphicObjectList[cnt];
            memset((void*)freeGraphicObj, 0, sizeof(GraphicObject));
            break;
        }      
    }
    DBG((CVR_FRQ, MOD_STT,  "getFreeGraphicObjectSlot Exit freeGraphicObj = %x cnt =%x\n",freeGraphicObj,cnt));
    return freeGraphicObj;
}

static uint32_t generateGraphicObjectTag(void)
{
    DBG((CVR_FRQ, MOD_STT,  " generateGraphicObjectTag Enter \n"));
    tagCounter++;
    if(tagCounter == FREE_SLOT_IDENTIFIER)
    {
        tagCounter++;
    }
    DBG((CVR_FRQ, MOD_STT,  "generateGraphicObjectTag Exit  tagCounter = %x\n",tagCounter));
    return tagCounter; 
}

int32_t destroyGraphicObject(TAG goTag)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    GraphicObject *graphicObject = NULL;
    DBG((CVR_FRQ, MOD_STT,  " destroyGraphicObject Enter \n"));
    graphicObject = getGraphicObject(goTag);
    if (graphicObject == NULL)
    {
        DBG((CVR_ERR, MOD_STT,  "destroyGraphicObject Exit_1 errorCode = %x\n",errorCode));
        return errorCode;
    }
    if (graphicObject->type == SUBTITLE) 
    {
        errorCode = clearAndDestroySubtitleGraphicObject(graphicObject);
        memset((void*)graphicObject, 0, sizeof(GraphicObject));
    }
    DBG((CVR_FRQ, MOD_STT,  "destroyGraphicObject Exit_2 errorCode = %x\n",errorCode));
    return errorCode;
}

GraphicObject* getGraphicObject(TAG goTag)
{
    GraphicObject *foundGraphicObject = NULL;   
    uint32_t cnt = 0;
    DBG((CVR_FRQ, MOD_STT,  "getGraphicObject Enter \n"));
    for (cnt = 0; cnt < MAX_GRAPHIC_OBJECTS_ALLOWED; cnt++)
    {
#ifdef ENABLE_LP64_SUPPORT
        if (graphicObjectList[cnt].graphicObjectTag == (uintptr_t)goTag )
#else
        if (graphicObjectList[cnt].graphicObjectTag == (uint32_t)goTag )
#endif /* ENABLE_LP64_SUPPORT */
        {
            foundGraphicObject = &graphicObjectList[cnt];
            break;
        }
    }
    if(foundGraphicObject == NULL)
    {
        DBG((CVR_ERR, MOD_STT,   " getGraphicObject not Exits for tag %x \n",goTag));
    }
    else
    {
        DBG((CVR_FRQ, MOD_STT,   " getGraphicObject Exits for tag %x , foundGraphicObject %X\n", goTag, foundGraphicObject));
    }
    return foundGraphicObject;
}

int32_t destroyAllGraphicObject(void)
{
    GraphicObject *graphicObject = graphicObjectList;
    uint32_t cnt = 0;
    int32_t errorCode = ERR_DAVINCI_OK;
    DBG((CVR_FRQ, MOD_STT,  "destroyAllGraphicObject Enter \n"));
    for (cnt = 0; cnt < MAX_GRAPHIC_OBJECTS_ALLOWED; cnt++)
    {
       /* SUBTITLE_OBJ enum value is zero which cannot be changed
           default slot reset value is also zero , hence check for
           graphicobjectTag to validate the object */
        if ((graphicObjectList[cnt].graphicObjectTag) && (graphicObjectList[cnt].type == SUBTITLE))
        {
            errorCode = errorCode | destroyGraphicObject((TAG)graphicObjectList[cnt].graphicObjectTag);
        }
        /* else destroy FP object */
        graphicObject++;
    }
    DBG((CVR_FRQ, MOD_STT,  "destroyAllGraphicObject Exit errorCode =%x \n",errorCode));
    return errorCode ;
}

int32_t getSubtitleGraphicObjectBPP(TAG goTag, BPP *bitsPerPixel)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    GraphicObject *graphicObject = NULL;
    DBG((CVR_FRQ, MOD_STT,  "getSubtitleGraphicObjectBPP Enter \n"));
    graphicObject = getGraphicObject(goTag);
    if (graphicObject != NULL)
    {    
        switch (graphicObject->data.st.num_colours)
        {
            case FOUR_COLORS: 
            *bitsPerPixel = BPP2;
            break;
            case SIXTEEN_COLORS: 
            *bitsPerPixel = BPP4;
            break;
            case TWO_FIVE_SIX_COLOURS: 
            *bitsPerPixel = BPP8;
            break;
            default:
            *bitsPerPixel = BPP8;
            break;
        }
        errorCode = ERR_DAVINCI_OK;
     }
     DBG((CVR_FRQ, MOD_STT,   "getSubtitleGraphicObjectBPP Exit errorCode = %x \n",errorCode));
     return errorCode;
}

int32_t getGraphicObjectData(TAG goTag,GRAPHIC_OBJ_DATA *goData)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    GraphicObject *graphicObject = NULL;
    uint32_t currentResolutionCanvas = {0};
    DavinciPlaneParams outPlaneParams = {0};
		
    DBG((CVR_FRQ, MOD_STT,  "getGraphicObjectData Enter \n"));
    graphicObject = getGraphicObject(goTag);
    if ((graphicObject == NULL) || (graphicObject->type != SUBTITLE) || (graphicObject->owner == GRAPHIC_OBJECT_OWENER_APP))
    {
        DBG((CVR_ERR, MOD_STT,  "getGraphicObjectData Exit_1 errorCode = %x\n",errorCode));
        return errorCode;   
    }
    errorCode = daVinci3_GetPlaneParameters(LGClientID,graphicObject->planeID, &outPlaneParams);
    if (errorCode != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_STT,  "getGraphicObjectData Exit_2 daVinci3_GetPlaneParameters Failed - errorCode = %x\n",errorCode));
        return errorCode;   
    }
	errorCode = daVinci3_CreateCanvas( LGClientID, "DYNAMIC_MEMORY",0, 0, outPlaneParams.outputWindow.width, outPlaneParams.outputWindow.height, (hDavinciCanvas*)&currentResolutionCanvas);
    if (errorCode != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_STT,  "getGraphicObjectData Exit_3 daVinci3_CreateCanvas Failed - errorCode = %x\n",errorCode));
        return errorCode;   
    }   
    errorCode = daVinci3_Blit(LGClientID, (hDavinciCanvas)currentResolutionCanvas, 0, 0, (outPlaneParams.outputWindow.width - 1), (outPlaneParams.outputWindow.height-1), (hDavinciCanvas)graphicObject->canvas, 0, 0, (graphicObject->data.st.width-1),(graphicObject->data.st.height-1),0,BLITMODE_NO_TRANSPARENT);
	if (errorCode != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_STT,  "getGraphicObjectData Exit_4 daVinci3_Blit Failed - errorCode = %x\n",errorCode));
        return errorCode;   
    }
    daVinci3_DestroyCanvas(LGClientID, (hDavinciCanvas)&graphicObject->canvas);

    graphicObject->canvas = currentResolutionCanvas;
    goData->datatag = (TAG)graphicObject->canvas;        
    goData->x = outPlaneParams.outputWindow.x;
    goData->y = outPlaneParams.outputWindow.y;
    goData->width = outPlaneParams.outputWindow.width;
    goData->height = outPlaneParams.outputWindow.height;
    memcpy(&goData->properties, &graphicObject->properties,sizeof(GRAPHIC_OBJ_PROPS));
    graphicObject->owner = GRAPHIC_OBJECT_OWENER_APP;     
    DBG((CVR_FRQ, MOD_STT,  "getGraphicObjectData Exit_5 errorCode = %x\n",errorCode));
    return errorCode;
}


int32_t arrangeSubtitleObjectInZOrder(TAG goTag, int8_t zOrder)
{
    int32_t errorCode = ERR_DAVINCI_OK;
    GraphicObject *graphicObject = NULL;

    DBG((CVR_FRQ, MOD_STT,  "arrangeSubtitleObjectInZOrder Enter: goTag %X, zOrder%d \n", goTag, zOrder));
    graphicObject = getGraphicObject(goTag);
    if ( graphicObject == NULL )
    {
        DBG((CVR_ERR, MOD_STT,  " arrangeSubtitleObjectInZOrder: Exit, Invalid graphicObject: errorCode =%x\n",ERR_DAVINCI_BADPARAM));
        return ERR_DAVINCI_BADPARAM;
    }
	errorCode = daVinci3_SetZOrder(LGClientID, graphicObject->planeID, zOrder);
	return errorCode;	
}

static uint32_t generateSubtitlePlaneTag(void)
{
    DBG((CVR_FRQ, MOD_STT,  " generateSubtitlePlaneTag Enter \n"));
    subtitlePlaneTag++;
    if(subtitlePlaneTag == FREE_SLOT_IDENTIFIER)
    {
        subtitlePlaneTag++;
    }
    DBG((CVR_FRQ, MOD_STT,  "generateSubtitlePlaneTag Exit  subtitlePlaneTag = %x\n",subtitlePlaneTag));
    return subtitlePlaneTag; 
}

static void updateSubtitleOutPutWindow(DavinciRect *stOutputWindow, GraphicObject *graphicObjectData)
{
    GenUtilProportionateRect currentResolutionRect = {0};
    
    DBG((CVR_FRQ, MOD_STT,  " updateSubtitleOutPutWindow Enter \n"));
    getSubtitleInputRectAndResolution(&currentResolutionRect, graphicObjectData);
    getSubtitleObjectRenderResolution(&currentResolutionRect);
    DBG((CVR_FRQ, MOD_STT,  "IN_RECT X=%d Y=%d W=%d H=%d ISW=%d ISH=%d OSW=%d OSH=%d\n",
                                currentResolutionRect.inputSrcRect.x,
                                currentResolutionRect.inputSrcRect.y,
                                currentResolutionRect.inputSrcRect.width,
                                currentResolutionRect.inputSrcRect.height,
                                currentResolutionRect.inputScreenWidth,
                                currentResolutionRect.inputScreenHeight,
                                currentResolutionRect.outputScreenWidth,
                                currentResolutionRect.outputScreenHeight));

    /* get the subtitle coordinate for the current resolution */
    computeSubtitleProportionateRect(&currentResolutionRect);
    DBG((CVR_FRQ, MOD_STT,  "updateSubtitleOutPutWindow calculated cx=%d cy=%d cw=%d ch=%d",currentResolutionRect.outputDstRect.x , currentResolutionRect.outputDstRect.y , currentResolutionRect.outputDstRect.width , currentResolutionRect.outputDstRect.height));
    updateSubtitleObjectDestRect(stOutputWindow,&currentResolutionRect);
    DBG((CVR_FRQ, MOD_STT,  "updateSubtitleOutPutWindow Exit \n"));
}



static void getSubtitleInputRectAndResolution(GenUtilProportionateRect *currentResolutionRect,GraphicObject *graphicObjectData)
{

    DBG((CVR_FRQ, MOD_STT,  "getSubtitleInputRectAndResolution Enter \n"));
    if (graphicObjectData->data.st.display_window_flag)
    {
        currentResolutionRect->inputSrcRect.x = graphicObjectData->data.st.display_window_min_x;
        currentResolutionRect->inputSrcRect.y = graphicObjectData->data.st.display_window_min_y;
        currentResolutionRect->inputSrcRect.width = graphicObjectData->data.st.display_window_max_x - graphicObjectData->data.st.display_window_min_x  + 1 ;
        currentResolutionRect->inputSrcRect.height = graphicObjectData->data.st.display_window_max_y - graphicObjectData->data.st.display_window_min_y + 1 ;
    }
    else
    {
        currentResolutionRect->inputSrcRect.x = graphicObjectData->data.st.x;
        currentResolutionRect->inputSrcRect.y = graphicObjectData->data.st.y;
        currentResolutionRect->inputSrcRect.width = graphicObjectData->data.st.width;
        currentResolutionRect->inputSrcRect.height= graphicObjectData->data.st.height;
    }
    currentResolutionRect->inputScreenWidth = graphicObjectData->data.st.display_width;
    currentResolutionRect->inputScreenHeight = graphicObjectData->data.st.display_height;
    DBG((CVR_FRQ, MOD_STT,  "getSubtitleInputRectAndResolution Exit \n"));
}

static void getSubtitleObjectRenderResolution(GenUtilProportionateRect *currentResolutionRect)
{
    DBG((CVR_FRQ, MOD_STT,  "getSubtitleObjectRenderResolution Enter \n"));
    if( IS_SUBTITLE_IN_PIG_WINDOW)
    {
        DBG((CVR_FRQ, MOD_STT,   "subtitle to be shown in video window \n"));
        DBG((CVR_FRQ, MOD_STT,  "getViewportWindowWidth() =%d getViewportWindowHeight() =%d \n",
        getViewportWindowWidth(), getViewportWindowHeight()));

        currentResolutionRect->outputScreenWidth = getViewportWindowWidth();
        currentResolutionRect->outputScreenHeight = getViewportWindowHeight();
    }
    else
    {
        currentResolutionRect->outputScreenWidth = osdresolution_getInputScreenWidth();
        currentResolutionRect->outputScreenHeight = osdresolution_getInputScreenHeight();
    }
    DBG((CVR_FRQ, MOD_STT,  "getSubtitleObjectRenderResolution Exit \n"));
}

static int32_t computeSubtitleProportionateRect(GenUtilProportionateRect *proportionateRect)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_FRQ, MOD_STT,  "computeSubtitleProportionateRect Enter \n"));
    if(proportionateRect != NULL)
    {
        DBG((CVR_FRQ, MOD_REF, "computeSubtitleProportionateRect IN_RECT X=%d Y=%d W=%d H=%d ISW=%d ISH=%d TSW=%d TSH=%d\n",
                                proportionateRect->inputSrcRect.x,
                                proportionateRect->inputSrcRect.y,
                                proportionateRect->inputSrcRect.width,
                                proportionateRect->inputSrcRect.height,
                                proportionateRect->inputScreenWidth,
                                proportionateRect->inputScreenHeight,
                                proportionateRect->outputScreenWidth,
                                proportionateRect->outputScreenHeight));
        proportionateRect->outputDstRect.x = ((proportionateRect->inputSrcRect.x * proportionateRect->outputScreenWidth) / proportionateRect->inputScreenWidth);
        proportionateRect->outputDstRect.y = ((proportionateRect->inputSrcRect.y * proportionateRect->outputScreenHeight) / proportionateRect->inputScreenHeight);
        proportionateRect->outputDstRect.width = ((proportionateRect->inputSrcRect.width * proportionateRect->outputScreenWidth) / proportionateRect->inputScreenWidth);
        proportionateRect->outputDstRect.height = ((proportionateRect->inputSrcRect.height * proportionateRect->outputScreenHeight) / proportionateRect->inputScreenHeight);
        rc = ERR_DAVINCI_OK;
        DBG((CVR_FRQ, MOD_REF, "computeSubtitleProportionateRect OUT_RECT X=%d Y=%d W=%d H=%d RC=%d\n",
                                proportionateRect->outputDstRect.x,
                                proportionateRect->outputDstRect.y,
                                proportionateRect->outputDstRect.width,
                                proportionateRect->outputDstRect.height,
                                rc));
    }
    DBG((CVR_FRQ, MOD_STT,  "computeSubtitleProportionateRect Exit \n"));
    return rc;
}

static void updateSubtitleObjectDestRect(DavinciRect *destRect,GenUtilProportionateRect *currentResolutionRect)
{

    DBG((CVR_FRQ, MOD_STT,  "updateSubtitleObjectDestRect Enter \n"));
    /* update the coodinates as per the current resolution */
    if( IS_SUBTITLE_IN_PIG_WINDOW)
    {
        /* Subtitle are to be shown in Quarter screen , add x and y position
        x and y values
        Proportionate is calculated keep 0,0 as reference
        */
        DBG((CVR_FRQ, MOD_STT,  "f_videoWindowRect.x =%d f_videoWindowRect.y =%d\n",
        getViewportWindowX() , getViewportWindowY()));
        DBG((CVR_FRQ, MOD_STT,  "calculated cx=%d cy=%d cw=%d ch=%d",currentResolutionRect->outputDstRect.x , currentResolutionRect->outputDstRect.y , currentResolutionRect->outputDstRect.width , currentResolutionRect->outputDstRect.height));
        destRect->x = currentResolutionRect->outputDstRect.x + getViewportWindowX() ;
        destRect->y = currentResolutionRect->outputDstRect.y + getViewportWindowY() ;
    }
    else
    {
        DBG((CVR_FRQ, MOD_STT,  "Graphic Object Dest co-ordinate update for Full Window\n"));
        destRect->x = currentResolutionRect->outputDstRect.x;
        destRect->y = currentResolutionRect->outputDstRect.y;
    }
    destRect->width = currentResolutionRect->outputDstRect.width;
    destRect->height = currentResolutionRect->outputDstRect.height;
    DBG((CVR_FRQ, MOD_STT,  "updated x=%d y=%d w=%d h=%d \n ",destRect->x, destRect->y, destRect->width, destRect->height));	
    DBG((CVR_FRQ, MOD_STT,  "updateSubtitleObjectDestRect Exit \n"));
}


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : adjustSubtitleOutPutWindow                                                                                              *
 *                                                                                                                              *
 *  Description   :
    Adjust the scaled graphic objects,
    If two subsequent source subtitles are adjecent to each other
    Ex: 1st subtitle 200,200,50,50
    2nd subtitle 200,249,50,50
    When above subtitles are scaled to different resolution (Ex:Video window resolution
    , EPG resolution differing Video resolution)
    Scaled subtiles will not be positioned in the same way because of proportinate algoritham
    Ex: 1st subtitle 50,50,30,30
    2nd subtile  50,80,30,30
    There is a gap of 1 Pixel between both subtitles and this appears as distortion
    Hence ensure that 2nd subtitle starts immediatly after 1st                                                                  *
 *                                                                                                                              *
 *  Returns       : returns the proper destRect                                                                                 *
 *                                                                                                                              *
 ********************************************************************************************************************************/
static void adjustSubtitleOutPutWindow(DavinciRect *outPutWindow, GraphicObject *graphicObjSlot)
{
	uint32_t cnt = 0 ;
	DavinciPlaneParams outPlaneParams = {0};
	
    DBG((CVR_FRQ, MOD_STT,  "adjustSubtitleOutPutWindow Enter \n"));
    for (cnt = 0; cnt < MAX_GRAPHIC_OBJECTS_ALLOWED; cnt++)
    {
        if (graphicObjectList[cnt].graphicObjectTag == (uint32_t)graphicObjSlot->graphicObjectTag)
        {
            break;
        }   
    }

	if(cnt > 0)
	{
	    /* This check is with subtitles rendered in Top-Down direction */
        if((graphicObjectList[cnt-1].data.st.y + graphicObjectList[cnt-1].data.st.height)==
             graphicObjectList[cnt].data.st.y)
        {           
            daVinci3_GetPlaneParameters(LGClientID, graphicObjectList[cnt-1].planeID, &outPlaneParams);
			outPutWindow->y = outPlaneParams.outputWindow.y + outPlaneParams.outputWindow.height;
			DBG((CVR_FRQ, MOD_STT,  "subtitles are aligned in top-down order \n"));
        }
        /* This check is with subtitles rendered in Down-Top direction */
        if((graphicObjectList[cnt].data.st.y + graphicObjectList[cnt].data.st.height) ==
             graphicObjectList[cnt-1].data.st.y)
        {            
            daVinci3_GetPlaneParameters(LGClientID, graphicObjectList[cnt-1].planeID, &outPlaneParams);
            outPutWindow->y = outPlaneParams.outputWindow.y - outPutWindow->height;
			DBG((CVR_FRQ, MOD_STT,  "subtitles are aligned in Down-top order \n"));
        }
	}
	DBG((CVR_FRQ, MOD_STT,  "adjustSubtitleOutPutWindow Exit \n"));
	
}

int32_t alignSubtitleToVideoWindow(void)
{  
    uint32_t cnt = 0;
    int32_t errorCode = ERR_DAVINCI_OK;
	DavinciRect videoWindowAlignedRect = {0};
	DavinciPlaneParams planeParams = {0};
	DAVINCI_PLANEPARAMS_PROP_ID planeParamId = DAVINCI_PLANE_OUTPUT_WINDOW;
    DBG((CVR_FRQ, MOD_STT,  "alignSubtitleToVideoWindow Enter \n"));
    for (cnt = 0; cnt < MAX_GRAPHIC_OBJECTS_ALLOWED; cnt++)
    {    
        if ((graphicObjectList[cnt].graphicObjectTag) && (graphicObjectList[cnt].type == SUBTITLE))
        {
            DBG((CVR_FRQ, MOD_STT,"  graphicObject cnt = %d being updated \n",cnt));
            updateSubtitleOutPutWindow(&videoWindowAlignedRect, &graphicObjectList[cnt]); 
	        adjustSubtitleOutPutWindow(&videoWindowAlignedRect, &graphicObjectList[cnt]);
			planeParams.outputWindow = videoWindowAlignedRect;
			errorCode = daVinci3_SetPlaneParams(LGClientID, &planeParams, &graphicObjectList[cnt].planeID , &planeParamId);
        }
    }
    DBG((CVR_FRQ, MOD_STT,  "alignSubtitleToVideoWindow Exit errorCode =%x \n",errorCode));
    return errorCode ;
}    


int32_t Subtitle_getCurrentDisplayState()
{
    uint32_t cnt = 0;
    
    for (cnt = 0; cnt < MAX_GRAPHIC_OBJECTS_ALLOWED; cnt++ )
    {
        if ( (graphicObjectList[cnt].objectOccupied == TRUE) &&
             (graphicObjectList[cnt].type == SUBTITLE) &&
             ( (graphicObjectList[cnt].state == GRAPHIC_OBJECT_AUTO_DISPLAYED)||
               (graphicObjectList[cnt].state == GRAPHIC_OBJECT_MANUAL_DISPLAYED)))
        {
            return 1;
        }      
    }

    return 0;

}

