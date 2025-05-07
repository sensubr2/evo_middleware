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
 * Description     :       It exposes all the interfaces to client module 
 *                         to support subtitles and finger prints feature 
 *
 ************************************************************************** */
#include <string.h>
#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apievent.h"
#ifdef ENABLE_GRAPHICS_PROFILING
#include "apirtc.h"
#endif
#include "ucos.h"
#include "coretask.h"
#include "cmi_cmm.h"
#include "coregui.h"
#include "ca_core.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "davinci2d.h"
#include "davinciglob.h"
#include "graphicobject.h"
#include "subtitleManager.h"
#include "genutil.h"
#include "davinci_profiling.h"
#include "apicagen.h"
#include "covertfp.h"
#ifdef FEATURE_ANIMAGIK_V3
#include "axaniminterface.h"
#endif
#include "overtfp.h"
#include "cdi.h"
#include "appqueue.h"

#define SD_SCREEN_WIDTH_720 (720)
#ifdef GRAPHICS_FP_POLL_MODEL
#define NO_FINGERPRINT        (0)
#define FINGERPRINT_IN_DISPLAY (1)
#endif  /* GRAPHICS_FP_POLL_MODEL */

/* The two includes "fprnt.h" & "fp_stubs.h" can be removed in box build */

static const OSDYUVCOLOUR f_fingerprint_colour_lookup[] =
 {
    FP_TRANS,
    FP_WHITE,
    FP_RED,
    FP_BLUE,

    FP_BLUE,/* Make sure there are no transparent entries after the zeroth,
               as the HDI does not allow this for OSD areas. */
    FP_BLUE,     FP_BLUE,     FP_BLUE,     FP_BLUE,
    FP_BLUE,     FP_BLUE,     FP_BLUE,     FP_BLUE,
    FP_BLUE,     FP_BLUE,     FP_BLUE,
};


#ifdef GRAPHICS_NATIVE_FP
static STATUS displayNativeFP(GRAPHIC_OBJECT_FP *go);
#ifdef FEATURE_ANIMAGIK_V3
static STATUS displayAnimNativeFP(GRAPHIC_OBJECT_FP *go);
#endif
static STATUS removeNativeFP(GRAPHIC_OBJECT_FP *go);
static STATUS GeneratePlaneFPCanvas(uint8_t* driverType, GRAPHIC_OBJECT_FP *go);
#else
static STATUS RemoveGraphicObject(TAG go_tag);
static STATUS DisplayGraphicObject(TAG go_tag);
#endif  /* GRAPHICS_NATIVE_FP */

static ULONG area_counter = 0;   /* used to generate a unique area_tag */
static GRAPHIC_OBJECT_FP go_list[MAX_NUM_GRAPHIC_OBJECTS];


GraphicObject graphicObjectList[MAX_GRAPHIC_OBJECTS_ALLOWED];
#ifdef ENABLE_LP64_SUPPORT
uintptr_t tagCounter = FREE_SLOT_IDENTIFIER;
#else
uint32_t tagCounter = FREE_SLOT_IDENTIFIER;
#endif /* ENABLE_LP64_SUPPORT */
#ifdef GRAPHICS_GO_RENDER_MODE_AUTO
GRAPHIC_OBJECT_RENDER_MODE graphicObjectRenderMode = GRAPHIC_OBJECT_RENDER_MODE_AUTO;
#else
GRAPHIC_OBJECT_RENDER_MODE graphicObjectRenderMode = GRAPHIC_OBJECT_RENDER_MODE_MANUAL;
#endif
OS_EVENT *graphicObjectLock = NULL; 
BOOLEAN graphicObjectShow = FALSE;

/* Semaphore for GraphicObjects synchronization. Used by subtitles & fingerprinting */
static OS_EVENT *go_semaphore=NULL; 


static STATUS GuiAddGraphicObjectToList(const OSDAREA *new_info, TAG *go_tag, 
                        USHORT num_colours, GRAPHIC_OBJ_TYPE go_type, BOOLEAN fp_scroll, FP_ANIM_PROPS * fp_scroll_props);
static STATUS GuiDisplayGraphicObjectFP(TAG go_tag);
static STATUS GuiRemoveGraphicObjectFP(TAG go_tag);
static void destroyAllFPObjects(void);

extern STATUS FreeOSDArea(TAG area_tag);
extern BOOLEAN DeleteFromAreaList(TAG area_tag);

static STATUS GenerateColorMap(OSDYUVCOLOUR *input, UBYTE *output, uint16_t numColours);
static STATUS GenerateBitmapCanvas(GRAPHIC_OBJ_TYPE go_type,GRAPHIC_OBJECT_FP *go_area);

/*  Semaphore operations for GraphicObjects synchronization. 
    Used by subtitles & fingerprinting                         */
extern STATUS APIDavinci_DestroyCanvas( DavinciCanvas **canvas );
extern STATUS APIDavinci_GetColourDepth( COLOUR_DEPTH *colour_depth);
extern STATUS APIDavinci_CreateCanvasFromImageData( UBYTE *driverName, UBYTE *imageData,
                                                    LONG imageDataLen, DavinciCanvas **returnResult ); 
extern STATUS APIDavinci_DestroyPlane(void *planeID);
extern int32_t APIDavinci_GetCurrentSubtitleDisplayState();
extern int32_t  cdi_getosdformat(uint32_t  *osdformat);                                                    
static uint32_t LGGraphicObject_SemPend(void);
static uint32_t LGGraphicObject_SemRelease(void);
static void GuiAddSimpleGraphicObjectToListFromParms(TAG * object, USHORT * parms, BOOLEAN fp_scroll, FP_ANIM_PROPS * fp_scroll_props);
static void *GuiGetGraphicObjectMemory(TAG go_tag);

static STATUS GetFPGraphicObjectData(TAG go_tag, GRAPHIC_OBJ_DATA *go_data);
STATUS GuiCreateGraphicObjectEx ( const GraphicObjectV2 *graphicObject, TAG *goTag);

#ifdef GRAPHICS_FP_POLL_MODEL
/*semaphore for fingerprint data synchronization between apptask and casmtask*/
static OS_EVENT *FP_semaphore=NULL; 
static GRAPHICS_FPDATA displayFPData = {FALSE,{0},0},removeFPData  = {FALSE,{0},0};
static UBYTE fpState = NO_FINGERPRINT;

static uint32_t Fingerprint_SemPend(void);
static uint32_t Fingerprint_SemRelease(void);
#endif  /* GRAPHICS_FP_POLL_MODEL */

#ifndef MIN_GO
#define MIN_GO( a, b )     ( ((a) < (b)) ? (a) : (b) )
#endif
#ifndef MAX_GO
#define MAX_GO( a, b )     ( ((a) > (b)) ? (a) : (b) )
#endif

/*****************************************************************************
 *
 *  Function Name : GuiClearGraphicObjectPool
 *  Description   : Clears the used graphic objects from the pool.
 *
 *  Arguments In  : NONE
 *  Modifies      : 
 *  Returns       : status    - always OK
 *    
 *****************************************************************************/
STATUS GuiClearGraphicObjectPool(void)
{
    /* dedicated API for subtitle */
    return (Subtitle_DestroyAllObjects());
}

STATUS GuiCreateGraphicObjectEx(const GraphicObjectV2 *graphicObject, TAG *goTag)
{
    STATUS status;
    PROFILING_SUBTITLE_VARIABLE_DECL;
    if (graphicObject->type == SUBTITLE)
    {
        DBG((CVR_FRQ, MOD_STT,  "Create object request\n"));
        status = Subtitle_CreateObject((SubtitleObject*)&(graphicObject->data.st), goTag);
        PROFILING_GET_TICKS;
        PROFILING_UPDATE_SUBTITLES_NODE((void *)tagCounter, OPERATION_GuiCreateGraphicObjectEx, diff_time, 0, 0, 0);
        return status;
    }
    else 
    {
        return ERR_DAVINCI_BADPARAM ;
    }
}

/*****************************************************************************
 *
 *  Function Name : GuiClearGraphicObject
 *  Description   : Clears the Graphic Object with the background colour supplied;
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *                : bg_colour - the background colour 
 *  Modifies      : 
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *    
 *****************************************************************************/
STATUS GuiClearGraphicObject(TAG go_tag, UBYTE bg_colour)
{
    /* This API is only subtitle 
       during refactoring see that FP is not affected */
    /* Currently this API is used to clear graphic object 
       during FP refactoring this API should be discarded */
    return(STATUS)(Subtitle_FillObject(go_tag, (uint32_t)bg_colour));
}

/*****************************************************************************
 *
 *  Function Name : GuiClearGraphicObjectTrueColor
 *  Description   : Clears the Graphic Object with the background colour supplied;
 *                  Currently this API is consumed by Simulator.
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *                : bg_colour - the background colour
 *  Modifies      :
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *
 *****************************************************************************/
STATUS GuiClearGraphicObjectTrueColor(TAG go_tag, ULONG colourInARGB)
{
    /* This API is only subtitle 
        during refactoring see that FP is not affected */
    return(STATUS)(Subtitle_FillObject(go_tag, (uint32_t)colourInARGB));
}

/*****************************************************************************
 *
 *  Function Name : GuiDrawGraphicObjectRow
 *  Description   : Writes the data supplied to the output bitmap, performing
 *                : BPP mapping if required.
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *                : x         - x coord wrt graphic object left edge
 *                : y         - y coord wrt graphic object top edge
 *                : *indata   - pointer to the data to be transferred
 *                : width     - the number of pixels to be transferred
 *  Modifies      : 
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *    
 *****************************************************************************/
STATUS GuiDrawGraphicObjectRow(TAG go_tag, USHORT x, USHORT y, UBYTE *indata, USHORT width)
{
    STATUS status;
    DBG((CVR_FRQ, MOD_STT,  "GuiDrawGraphicObjectRow request\n"));
    PROFILING_TIME_DECLARATION(prev_time,curr_time,tdiff);
    PROFILING_GET_START_TIME(prev_time);
    status = Subtitle_DecodeBitmapRow(go_tag, x, y, indata, width);
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,tdiff);
    PROFILING_UPDATE_SUBTITLES_NODE(go_tag, OPERATION_GuiDrawGraphicObjectRow, 0, 0, 0, tdiff);
    return status;
}
/*****************************************************************************
 *  Function Name : GuiDrawGraphicObjectImage
 *  Description   : Writes the data supplied to the output bitmap, performing
 *                  This is done for SMPTE-TT subtitles, and these subtitles are in PNG format
 *                  This has been implemented for any image format.
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *                : x         - x coord wrt graphic object left edge
 *                : y         - y coord wrt graphic object top edge
 *                : *imageData   - pointer to image(PNG/JPEG/bitmap) data to be transferred
 *                : imageDataLength - Length of image data
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *
 *****************************************************************************/
STATUS GuiDrawGraphicObjectImage(TAG go_tag, USHORT x, USHORT y, UBYTE *imageData, ULONG imageDataLength)
{
    STATUS status;
    DBG((CVR_FRQ, MOD_STT,  "GuiDrawGraphicObjectImage request\n"));
    PROFILING_TIME_DECLARATION(prev_time,curr_time,tdiff);
    PROFILING_GET_START_TIME(prev_time);
    status = (STATUS)Subtitle_DecodeImage(go_tag, x, y, imageData, imageDataLength);
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,tdiff);
    PROFILING_UPDATE_SUBTITLES_NODE(go_tag, OPERATION_GuiDrawGraphicObjectImage, 0, 0, 0, tdiff);
    return status;
}
/*****************************************************************************
 *
 *  Function Name : GuiReadDimensionFromImageData
 *  Description   : Reads image dimension from image header
 *
 *  Arguments In  : x         - x coord wrt graphic object left edge
 *                : y         - y coord wrt graphic object top edge
 *                : *indata   - pointer to the PNG data to be transferred
 *                : len       - length of PNG data
 *                : bgColor   - if PNG decode fails, then fill the with bgColor
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *
 *****************************************************************************/
STATUS GuiReadDimensionFromImageData( UBYTE* imageData, ULONG imageDataSize, USHORT *width, USHORT *height)
{
    STATUS status;
    DBG((CVR_FRQ, MOD_STT,  "GuiReadDimensionFromImageData request\n"));
    status = (STATUS)Subtitle_ReadDimensionFromImageHeader( imageData, imageDataSize, width, height);
    return status;
}
/*****************************************************************************
 *
 *  Function Name : GuiDisplayGraphicObject
 *  Description   : Sends an event to the EPG to trigger display of bitmap.
 *                : Payload contains a unique identifier, the basic display
 *                : parameters and the tag to a CMM block which contains the  
 *                : palette followed by the BPP1 or BPP8 bitmap data.
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *  Modifies      : 
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *    
 *****************************************************************************/
STATUS GuiDisplayGraphicObject(TAG go_tag)
{
    PROFILING_SUBTITLE_VARIABLE_DECL;
    PROFILING_GET_TICKS;
    PROFILING_UPDATE_SUBTITLES_NODE(go_tag, OPERATION_GuiDisplayGraphicObject, 0, 0, diff_time, 0);
    DBG((CVR_FRQ, MOD_STT,  "GuiDisplayGraphicObject request go_tag = %d \n",go_tag));
    return(STATUS)(Subtitle_DisplayObject(go_tag));
}


/*****************************************************************************
 *
 *  Function Name : GuiRemoveGraphicObject
 *  Description   : Given a graphic_object tag, releases the bitmap memory
 *                : associated with that tag and frees the graphic obj slot.
 *                : Must also post 'remove' event to EPG if obj has been sent.
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *  Modifies      : 
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *    
 *****************************************************************************/
STATUS GuiRemoveGraphicObject(TAG go_tag)
{
    DBG((CVR_FRQ, MOD_STT,  "GuiRemoveGraphicObject request go_tag = %d \n",go_tag));  
    return (STATUS)(Subtitle_DestroyObject (go_tag));
}

/*****************************************************************************
 *
 *  Function Name : GuiGetGraphicObjectBPP
 *  Description   : Gets the BPP of a graphic_object given its tag 
 *
 *  Arguments In  : go_tag         - the graphic_object's 'index'
 *  Modifies      : bits_per_pixel - the BPP
 *  Returns       : status         - OK or NOT_OK if area_tag not found
 *    
 *****************************************************************************/
 STATUS GuiGetGraphicObjectBPP(TAG go_tag, BPP *bits_per_pixel)
 {  
     return(STATUS)(Subtitle_GetObjectBPP(go_tag, bits_per_pixel));
 } 


/* GuiDrawTextTrueColor */
/* Uses multi-line text drawing */
/* can be called from within the core eg fingerprinting and subtitles */

STATUS GuiDrawTextTrueColor(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const FONT_FORMAT_TRUECOLOUR *font_format)
{
    STATUS status;
    DBG((CVR_FRQ, MOD_STT, "GuiRemoveGraphicObject request area_tag = %d \n",area_tag));
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = Subtitle_DrawText(area_tag, x, y, width,  height, string, font_format);
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_SUBTITLES_NODE(area_tag, OPERATION_GuiDrawTextTrueColor, 0, 0, 0, diff_time);
    return status;
}


void daVinciGraphicObjectLock(void)
{
    UBYTE errorCode;
    DBG((CVR_API, MOD_STT, " daVinciGraphicObjectLock Enter \n"));
    /* Move semaphore creation to cdi_hd for optimization */
    if(graphicObjectLock == NULL)
    {
        /* Create the semaphore only once */
        graphicObjectLock   =  OSSemCreate((USHORT)1);
    }
    OSSemPend(graphicObjectLock, OS_NO_TIMEOUT, &errorCode);
    DBG((CVR_API, MOD_STT,    " daVinciGraphicObjectLock Exit err =%x \n",errorCode));
}
/* Release Graphic Object Semaphore */
void daVinciGraphicObjectUnLock(void) 
{
    DBG((CVR_API, MOD_STT,   " daVinciGraphicObjectUnLock Enter \n"));
    OSSemPost(graphicObjectLock);
    DBG((CVR_API, MOD_STT, " daVinciGraphicObjectUnLock Exit \n"));
}

void clearAllGraphicObjects(void)
{
    Subtitle_DestroyAllObjects();
    destroyAllFPObjects();
    
}

STATUS davinciGraphicObjectAlignToVideoWindow(void)
{
    int32_t errorCode = NOT_OK;
    DBG((CVR_API, MOD_STT, " davinciGraphicObjectAlignToVideoWindow Enter \n"));
    errorCode = Subtitle_AlignToVideoWindow();  
    DBG((CVR_API, MOD_STT, " davinciGraphicObjectAlignToVideoWindow Exit errorCode = %x\n",errorCode));
    return errorCode;
}

/*############################## FINGER PRINT #############################*/
/*############################## FINGER PRINT #############################*/


static void destroyAllFPObjects()
{
    GRAPHIC_OBJECT_FP *area = NULL ;
    USHORT count = 0 ;  
    
    for (count = 0; count < MAX_NUM_GRAPHIC_OBJECTS; count++)
    {
        area = &go_list[count];

        if ( area->go_tag != NULL )
        {
            GuiRemoveGraphicObjectFP ( area->go_tag );
            area->go_tag = NULL;
        }
    }
}
/*****************************************************************************
 *
 *  Function Name : CORE_GuiAddSimpleGraphicObjectToListFromParms
 *  Description   : This routine is used by casm to add a object so it 
 *                  can be send to the EPG.
 *                  This parms are the bit packed string suppluied by the CA. The routine
 *                  GraphicObjectDetailsFromParm unpacks this data and is defined in fprnt.c.
 *
 *  Arguments In  : object - the graphic_object's 'index'
 *  Modifies      : parms  - a string of bytes with the objects details embedded.
 *  Returns       : void
 *    
 *****************************************************************************/
void CORE_GuiAddSimpleGraphicObjectToListFromParms(TAG * object, USHORT * parms,
                                        BOOLEAN fp_scroll, FP_ANIM_PROPS * fp_scroll_props)
{
    GuiAddSimpleGraphicObjectToListFromParms(object, parms, fp_scroll, fp_scroll_props);
}

/*****************************************************************************
 *
 *  Function Name : GuiAddSimpleGraphicObjectToListFromParms
 *  Description      : This routine is used by casm to add a object so it 
 *                     can be send to the EPG.
 *              This parms are the bit packed string suppluied by the CA. The routine
 *              GraphicObjectDetailsFromParm unpacks this data and is defined in fprnt.c.
 *
 *  Arguments In  : object - the graphic_object's 'index'
 *  Modifies      : parms  - a string of bytes with the objects details embedded.
 *  Returns       : void
 *    
 *****************************************************************************/

static void GuiAddSimpleGraphicObjectToListFromParms(TAG * object, USHORT * parms, BOOLEAN fp_scroll, FP_ANIM_PROPS * fp_scroll_props)
{

    OSDAREA osdarea;

    osdarea.width   = parms[0];
    osdarea.height  = parms[1];
    osdarea.x_start = parms[2];
    osdarea.y_start = parms[3];

    osdarea.palette = (OSDYUVCOLOUR*)&f_fingerprint_colour_lookup[0];
    osdarea.c4_16   = FOUR_COLOURS;
         
    /* Create object */
    GuiAddGraphicObjectToList(&osdarea, object, 2, FINGERPRINT_CANVAS, fp_scroll, fp_scroll_props);
    
}

/*****************************************************************************
 *
 *  Function Name : GuiAddGraphicObjectToList
 *  Description   : Checks to see if there is a free space in the array of 
 *                : graphic_objects. If so, a slot is claimed and initialised
 *                : with values, inluding those supplied in the *osdarea.
 *
 *  Arguments In  : *osdarea  - pointer to the basic area parameters
 *                : *go_tag   - pointer to the tag for the newly created object
 *                : num_colours - the number of colours defined in the palette
 *                : go_type   - indicates if subtitle or fingerprint
 *  Modifies      : 
 *  Returns       : status    - OK if new graphic object is created, else NOT_OK
 *    
 *****************************************************************************/
static STATUS GuiAddGraphicObjectToList(const OSDAREA *new_info, TAG *go_tag, 
                          USHORT num_colours, GRAPHIC_OBJ_TYPE go_type, BOOLEAN fp_scroll, FP_ANIM_PROPS * fp_scroll_props)
{
    GRAPHIC_OBJECT_FP *new_area;  /* points to the newly allocated graphic_object, if successful */
    BOOLEAN found = FALSE;     /* TRUE if free item found       */
    STATUS retstate = OK;     /* return status of the function */ 
    USHORT count;              /* simple loop counter           */
    static USHORT offset = 0;  /* starts search at next free position each time */
    OSDAREA osd_area;
    STATUS status = OK ;
    OSDYUVCOLOUR *palette = NULL;

    DBG((CVR_API,MOD_FP ,"INFO: GuiAddGraphicObjectToList enter GoTag:%#x NoColor:%d Type:%d",  go_tag,num_colours,go_type ));
    memcpy(&osd_area,new_info, sizeof(osd_area));

    LGGraphicObject_SemPend();
    /* check for a free area */
    /*Graphics doesn't use FINGERPRINT anymore. So the type is remapped.*/
    if(go_type == FINGERPRINT)
        go_type = FINGERPRINT_CANVAS;
    
    for (count = 0; count < MAX_NUM_GRAPHIC_OBJECTS; count++)
    {
        new_area = &go_list[(count + offset) % MAX_NUM_GRAPHIC_OBJECTS];
        if (new_area->go_tag == NULL) 
        {   
            found = TRUE;
            offset++;
            break;
        }
    } 

    if (found == TRUE)
    { 
        area_counter++;
        if (area_counter == 0)     /* If counter has wrapped around to zero, then ... */
        {
            area_counter++;         /* ... increment it, as zero means "area not used" */
        }
        
        /* set up the new_area values */
        memset(new_area, 0, sizeof(GRAPHIC_OBJECT_FP));   /* wipe over any previous area info */
        memcpy(&new_area->osdarea, new_info, sizeof(OSDAREA)); /* write osdarea info */
        if(num_colours)
        {
            /* Allocate memory to store the palette. Subtitle palette usually contains 2 or 4 entries in it */
            palette = APIPseudoMalloc(num_colours * sizeof(OSDYUVCOLOUR));
            if(palette != NULL)
            {
                int i = num_colours;
                uint32_t osdformat=0;
                /* Store all the entries of the palette */
                memcpy(palette,new_area->osdarea.palette, num_colours * sizeof(OSDYUVCOLOUR));
                cdi_getosdformat(&osdformat);
                if(osdformat == ARGB_1555)
                {
                /* Convert all alpha (transp) values below 32 to zero */
                    while(i>0)
                    {
                        if(palette[i-1].transp < 32) palette[i-1].transp = 0;
                        i--;
                    }
                 }
                new_area->osdarea.palette = (const OSDYUVCOLOUR *)palette;
                /* Store all the entries of the palette */
            }
            else
            {
                new_area->osdarea.palette = NULL;
                DBG((CVR_ERR,MOD_FP,"ERROR: GuiAddGraphicObjectToList: Unable to allocate memory for Palette"));
            }
        }
        new_area->go_tag     = (TAG)area_counter; 
        new_area->go_type    = go_type;
        new_area->sent       = FALSE;
        new_area->mem_owned  = FALSE;
        new_area->fp_scrollable = fp_scroll;
#ifdef FEATURE_ANIMAGIK_V3
        new_area->fp_anim_props.anim_duration = fp_scroll_props->anim_duration;
        new_area->fp_anim_props.start_pos.xPos = fp_scroll_props->start_pos.xPos;
        new_area->fp_anim_props.start_pos.yPos = fp_scroll_props->start_pos.yPos;
        new_area->fp_anim_props.end_pos.xPos = fp_scroll_props->end_pos.xPos;
        new_area->fp_anim_props.end_pos.yPos = fp_scroll_props->end_pos.yPos;
        new_area->fp_anim_props.width = fp_scroll_props->width;
        new_area->fp_anim_props.height = fp_scroll_props->height;
#endif /*FEATURE_ANIMAGIK_V3*/

        new_area->properties.bits_per_pixel = (go_type == FINGERPRINT_CANVAS) ? BPP1 : BPP8;
        new_area->properties.num_colours    = num_colours;
        new_area->properties.num_bitmaps    = 1; /* fixed at 1 bitmap for now */
        new_area->properties.period_ms        = 0; /* unused when 1 bitmap */
        
        /* Create the dynamic area */
        osd_area.x_start = 0;
        osd_area.y_start = 0;

        if(go_type == FINGERPRINT_CANVAS)
        {
#ifdef ENABLE_LP64_SUPPORT
            status = CMIMemoryRequest(&new_area->mem_tag, 
                                          NO_DISCARD,
                                          (size_t)(((int32_t)(new_area->osdarea.height * new_area->osdarea.width))
                                          + (num_colours * sizeof(OSDYUVCOLOUR))));
#else
            status = CMIMemoryRequest(&new_area->mem_tag, 
                                          NO_DISCARD,
                                          (size_t)((new_area->osdarea.height * new_area->osdarea.width)
                                          + (num_colours * sizeof(OSDYUVCOLOUR))));
#endif
        }
        else if(go_type == SUBTITLE_CANVAS)
        {
            status = RequestOSDAreaXt( &osd_area, &new_area->area_tag, AREA_TYPE_DYNAMIC_MEMORY);
        }
        
        if(status == OK)
        {
            *go_tag = new_area->go_tag;        /* Tag value to be passed back up */
            new_area->mem_owned = TRUE;
        }
        else
        {
            *go_tag = NULL;
            new_area->go_tag = NULL;  /* Release object slot if Canvas (Area) creation fails */
            retstate = NOT_OK;
            DBG((CVR_ERR,MOD_FP,"ERROR: GuiAddGraphicObjectToList: Canvas (Area) (wxh= %dx%d) creation fails",(int)osd_area.x_start,(int)osd_area.y_start));
        }
    }    
    else
    {
        DBG((CVR_ERR,MOD_FP,"ERROR: GuiAddGraphicObjectToList: SLOT NOT FOUND  "));
        retstate = NOT_OK;
    }
    LGGraphicObject_SemRelease();
    if(retstate != OK)
    {
        DBG((CVR_ERR,MOD_FP,"ERROR: GuiAddGraphicObjectToList: FAILED  "));
    }
	DBG((CVR_API,MOD_FP,"GuiAddGraphicObjectToList exit retstate=%d",retstate));
    return (retstate);

} 

/*****************************************************************************
 *
 *  Function Name : CORE_GuiDisplayGraphicObject
 *  Description   : Sends an event to the EPG to trigger display of bitmap.
 *                : Payload contains a unique identifier, the basic display
 *                : parameters and the tag to a CMM block which contains the  
 *                : palette followed by the BPP1 or BPP8 bitmap data.
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *  Modifies      : 
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *    
 *****************************************************************************/
STATUS CORE_GuiDisplayGraphicObject(TAG go_tag)
{
    return GuiDisplayGraphicObjectFP(go_tag);
}

static STATUS GuiDisplayGraphicObjectFP(TAG go_tag)
{

    STATUS retstate = OK; 

#ifdef GRAPHICS_NATIVE_FP
    GRAPHIC_OBJECT_FP *go = NULL;
#endif

    LGGraphicObject_SemPend(); 
#ifdef GRAPHICS_NATIVE_FP
   if ((go = GuiGetGraphicObject(go_tag)) != NULL)
    {
        if (go->fp_scrollable == TRUE)
        {
#ifdef FEATURE_ANIMAGIK_V3
            retstate = displayAnimNativeFP(go);
#endif /*FEATURE_ANIMAGIK_V3*/
        }
        else
        {
            retstate = displayNativeFP(go);
        }
    }
    else
    {
     DBG((CVR_ERR,MOD_FP,"DisplayGraphicObject: Graphic Object NOT FOUND: Tag:%#x\n",go_tag));
    }
#else
    retstate = DisplayGraphicObject(go_tag);
#endif
        
    LGGraphicObject_SemRelease();
    return retstate;
}

#ifdef GRAPHICS_NATIVE_FP
static STATUS displayNativeFP(GRAPHIC_OBJECT_FP *go)
{
    STATUS retstate = ERR_DAVINCI_OK;
    DavinciPlaneParams planeParams = {0};
    DavinciRect FParea = {0,0,0,0};
    void * planeID = NULL;
    DBG((CVR_API,MOD_FP,"displayNativeFP: Enter - TAG:%d ", go->go_tag));

    FParea.x = (USHORT)go->osdarea.x_start;
    FParea.y = (USHORT)go->osdarea.y_start;
    FParea.width = go->osdarea.width;
    FParea.height = go->osdarea.height;   
    planeParams.name = (UBYTE *)"NativeFP";
    planeParams.visible = FALSE;
    planeParams.zOrder = 1;
    planeParams.type = PLANE_TYPE_SURFACE;
    planeParams.size.width = FParea.width;
    planeParams.size.height = FParea.height;
    planeParams.inputWindow.x = 0;
    planeParams.inputWindow.y = 0;
    planeParams.inputWindow.width = FParea.width;
    planeParams.inputWindow.height = FParea.height;
    planeParams.outputWindow = FParea;
    planeParams.appID = (void *)DAVINCI_APP_ID_OVERT_FP;
    planeParams.globalAlpha = 255;
    retstate |= daVinci3_CreatePlane(LGClientID, &planeParams,&planeID);
    retstate |= GeneratePlaneFPCanvas((uint8_t *)"NativeFP",go);
    FingerPrint_SetParams(TRUE,go->go_tag,planeID,&FParea);
    retstate |= FingerPrint_Renderer();
    DBG((CVR_MJR,MOD_FP,"displayNativeFP: FParea[%d %d %d %d] planeID=%x go->area_tag=%x ",FParea.x,FParea.y,FParea.width,FParea.height,planeID,go->area_tag));
    DBG((CVR_API,MOD_FP,"displayNativeFP: Exit - retstate:%d ", retstate));
    return retstate;

}

#ifdef FEATURE_ANIMAGIK_V3
static STATUS displayAnimNativeFP(GRAPHIC_OBJECT_FP *go)
{
    STATUS retstate = ERR_DAVINCI_OK;
    DavinciPlaneParams planeParams = {0};
    DavinciRect FParea = {0,0,0,0};
    void * planeID = NULL;
    DBG((CVR_API,MOD_FP,"displayAnimNativeFP: Enter - TAG:%d ", go->go_tag));
    FParea.x = (USHORT)go->fp_anim_props.start_pos.xPos;
    FParea.y = (USHORT)go->fp_anim_props.start_pos.yPos;
    FParea.width = (USHORT)go->fp_anim_props.width;
    FParea.height = (USHORT)go->fp_anim_props.height;
    planeParams.name = (UBYTE *)"AnimNativeFP";
    planeParams.visible = FALSE;
    planeParams.zOrder = 1;
    planeParams.type = PLANE_TYPE_COLOR;
    planeParams.appID = (void *)DAVINCI_APP_ID_OVERT_FP;
    planeParams.globalAlpha = 255;
    planeParams.size.width = daVinci3_GetCurrentOSDWidth();
    planeParams.size.height = daVinci3_GetCurrentOSDHeight();
    planeParams.inputWindow.x = 0;
    planeParams.inputWindow.y = 0;
    planeParams.inputWindow.width = (USHORT)go->fp_anim_props.width;
    planeParams.inputWindow.height = (USHORT)go->fp_anim_props.height;
    planeParams.outputWindow.x = 0;
    planeParams.outputWindow.y = 0;
    planeParams.outputWindow.width = daVinci3_GetCurrentOSDWidth();
    planeParams.outputWindow.height = daVinci3_GetCurrentOSDHeight();
    retstate |= daVinci3_CreatePlane(LGClientID, &planeParams,&planeID);
    retstate |= GeneratePlaneFPCanvas((uint8_t *)"DYNAMIC_MEMORY",go);
    FingerPrint_SetParams(TRUE,go->go_tag,planeID,&FParea);
    retstate |= FingerPrint_Anim_Renderer();
    DBG((CVR_MJR,MOD_FP,"displayAnimNativeFP: FParea[%d %d %d %d] planeID=%x go->area_tag=%x ",FParea.x,FParea.y,FParea.width,FParea.height,planeID,go->area_tag));
    DBG((CVR_API,MOD_FP,"displayAnimNativeFP: Exit - retstate:%d ", retstate));
    return retstate;
}
#endif /*FEATURE_ANIMAGIK_V3*/

#else   /* If GRAPHICS_NATIVE_FP is not defined */
static STATUS DisplayGraphicObject(TAG go_tag)
{
    GRAPHIC_OBJECT_FP *area = NULL;   /* will hold the info for the current graphic_object */
    PL_GRAPHIC_OBJECT_DISPLAY payload;
    STATUS retstate = OK;    /* return status */

    /*  The graphic_object should not be destroyed during the midst of posting it to the application.
        This synchronization mechanism avoids posting of invalid graphic_object. */
    DBG((CVR_FRQ, MOD_STT,"GuiDisplayGraphicObject: Tag:%#x\n",go_tag));
    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
        payload.go_tag  = area->go_tag;
        payload.go_type = area->go_type;
#ifdef GRAPHICS_FP_POLL_MODEL        
        if(area->go_type == FINGERPRINT_CANVAS)
        {
            Fingerprint_SemPend();
            /*clear the remove request if display is pending and display request will be overwrite with the new display request*/
            if(displayFPData.pending == TRUE)
            {
                removeFPData.pending   = FALSE;
                removeFPData.goPayload.go_tag = 0;
                removeFPData.goPayload.go_type = 0;
                removeFPData.eventType = 0;
            }
            /*Register a new display request or overwrite the previous display request.*/
            displayFPData.pending = TRUE;
            displayFPData.goPayload.go_tag = area->go_tag;
            displayFPData.goPayload.go_type= area->go_type;
            displayFPData.eventType = EV_GRAPHIC_OBJECT_DISPLAY;
            area->sent = TRUE;
            DBG((CVR_FRQ, MOD_STT,"@@DisplayGraphicObject: Cache Request\n"));
            Fingerprint_SemRelease();
        }

        retstate = OSQEasyPost(&payload, sizeof(PL_GRAPHIC_OBJECT_DISPLAY), APP_EV_QUEUE, 
                        SUB_TASK, APP_TASK, EV_GRAPHIC_OBJECT_DISPLAY);
#else
        
        retstate = CORE_PostApplicationEventEx(EV_GRAPHIC_OBJECT_DISPLAY, &payload, 
                        sizeof(PL_GRAPHIC_OBJECT_DISPLAY), APPQUEUE_PRIORITY_HIGH);

#endif  /* GRAPHICS_FP_POLL_MODEL */

        if ( retstate == OK )
        {
            area->sent = TRUE;
            DBG((CVR_FRQ, MOD_STT,"GuiDisplayGraphicObject: OSQEasyPost POSTED: Tag:%#x\n",go_tag));
        }
        else
        {
            DBG((CVR_ERR, MOD_STT,"GuiDisplayGraphicObject: OSQEasyPost FAILED: Tag:%#x\n",go_tag));
        }
    }
    else
    {
         DBG((CVR_MJR, MOD_STT,"GuiDisplayGraphicObject: Graphic Object NOT FOUND: Tag:%#x\n",go_tag));
    }
    
    return retstate;
}
#endif /* GRAPHICS_NATIVE_FP */


/*****************************************************************************
 *
 *  Function Name : CORE_GuiRemoveGraphicObject
 *  Description   : Given a graphic_object tag, releases the bitmap memory
 *                : associated with that tag and frees the graphic obj slot.
 *                : Must also post 'remove' event to EPG if obj has been sent.
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *  Modifies      : 
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *    
 *****************************************************************************/
STATUS CORE_GuiRemoveGraphicObject(TAG go_tag)
{
    return GuiRemoveGraphicObjectFP(go_tag);
}


static STATUS GuiRemoveGraphicObjectFP(TAG go_tag)
{
    STATUS retstate = ERR_DAVINCI_FAILED;  

#ifdef GRAPHICS_NATIVE_FP
    GRAPHIC_OBJECT_FP *area = NULL; 
#endif    

    LGGraphicObject_SemPend();
#ifdef GRAPHICS_NATIVE_FP    
    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
        retstate = removeNativeFP(area);
    }
    else
    {
        DBG((CVR_ERR,MOD_FP,"GuiRemoveGraphicObject: Graphic Object NOT FOUND: Tag:%#x. Suggestion: Please verify whether it has alrady removed while displaying composite GraphicObject\n",go_tag));
    }
#else    
    retstate = RemoveGraphicObject(go_tag);
#endif

    LGGraphicObject_SemRelease();
    return retstate;
}

#ifdef GRAPHICS_NATIVE_FP
static STATUS removeNativeFP(GRAPHIC_OBJECT_FP *go)
{
    STATUS retstate = ERR_DAVINCI_FAILED;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t goTag = 0;
    uintptr_t PlaneID = 0;
#else
    int32_t goTag = 0;
    int32_t PlaneID = 0;
#endif /* ENABLE_LP64_SUPPORT */
    DBG((CVR_API,MOD_FP,"removeNativeFP: Enter "));

    DBG((CVR_MJR,MOD_FP,"removeNativeFP: go->go_tag=%d  area->area_tag=%x ",go->go_tag,go->area_tag));
    if(go->fp_scrollable == TRUE)
    {
        DBG((CVR_MJR,MOD_FP,"removeNativeFP: fp_scrollable = %d\n", go->fp_scrollable));
#ifdef FEATURE_ANIMAGIK_V3
        FingerPrint_Anim_Destroy();
#endif
        go->fp_scrollable = FALSE;
    }

    if(go->osdarea.palette != NULL)
    {
        DBG((CVR_MJR,MOD_FP,"removeNativeFP: Freeing the OSD Palette pointer"));
        APIPseudoFree((void *)go->osdarea.palette);
        go->osdarea.palette = NULL;
    } 
    if(go->mem_tag != NULL)
    {
        DBG((CVR_MJR,MOD_FP,"removeNativeFP: Freeing the FingerPrint Bitmap pointer"));
        CMIMemoryRelease(&go->mem_tag); /*Freeing the fingerprint bitmap pointer*/
    }

    FingerPrint_GetTagAndPlaneID(&goTag, &PlaneID);

    if(go->go_tag == (void *)goTag)
    {
        DBG((CVR_MJR,MOD_FP,"removeNativeFP plane and canvas is destroyed goTag=%d PlaneID=%x",goTag,PlaneID));
        retstate = APIDavinci_DestroyCanvas((DavinciCanvas**)&go->area_tag);
        retstate |= APIDavinci_DestroyPlane((void *)PlaneID);
    }
    FingerPrint_SetParams(FALSE,NULL,NULL,NULL);
    go->go_tag = NULL;  /* free up graphic_object 'slot' */
    DBG((CVR_API,MOD_FP,"removeNativeFP: Exit - retstate=%d ",retstate));
    return retstate;

}

#else   /* If GRAPHICS_NATIVE_FP not defined */
static STATUS RemoveGraphicObject(TAG go_tag)
{
    GRAPHIC_OBJECT_FP *area = NULL;   /* will hold the info of the current graphic_object */
    PL_GRAPHIC_OBJECT_REMOVE payload;
    STATUS retstate = NOT_OK;    /* return status */

    /* if the area exists */
    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
        DBG((CVR_FRQ, MOD_STT,"RemoveGraphicObject:area->go_tag = [%d]\n",area->go_tag));
        retstate = OK;
        /* and if it has been posted to the iApp */
        if(area->osdarea.palette != NULL)
        {
            APIPseudoFree((void *)area->osdarea.palette);
            area->osdarea.palette = NULL;
        }    
        if (area->sent == TRUE)
        {
            TAG da;
            payload.go_tag = area->go_tag;
#ifdef GRAPHICS_FP_POLL_MODEL            
            payload.go_type = area->go_type;
            if(area->go_type == FINGERPRINT_CANVAS)
            {
                Fingerprint_SemPend();
                /*cache remove request*/
                if (removeFPData.pending == FALSE)
                {
                    removeFPData.pending   = TRUE;
                    removeFPData.goPayload.go_tag = area->go_tag;
                    removeFPData.goPayload.go_type = area->go_type;
                    removeFPData.eventType = EV_GRAPHIC_OBJECT_REMOVE;
                    DBG((CVR_FRQ, MOD_STT,"@@RemoveGraphicObject: Cache Remove Request\n"));
                }
                /*Drop FingerPrint Remove Request And Clear Prev display Request*/
                else
                {
                    displayFPData.pending = FALSE;
                    displayFPData.goPayload.go_tag = 0;
                    displayFPData.goPayload.go_type= 0;
                    displayFPData.eventType = 0;
                    DBG((CVR_FRQ, MOD_STT,"@@RemoveGraphicObject: Drop FingerPrint Remove Request And Clear Prev Request\n"));
                }
                Fingerprint_SemRelease();
            }

            OSQEasyPost(&payload, sizeof(PL_GRAPHIC_OBJECT_REMOVE),APP_EV_QUEUE,
                SUB_TASK, APP_TASK, EV_GRAPHIC_OBJECT_REMOVE);
                   
#else
            CORE_PostApplicationEventEx(EV_GRAPHIC_OBJECT_REMOVE, &payload, 
                        sizeof(PL_GRAPHIC_OBJECT_REMOVE), APPQUEUE_PRIORITY_HIGH);

#endif  /* GRAPHICS_FP_POLL_MODEL */            

            if(area->mem_owned == TRUE)
            {  /* iApp has not yet taken the ownership of the canvas by calling 
                  APIGetGraphicObjectData(....) 
                  So, free the area (including canvas)                        */
                area->mem_owned = FALSE;
                if(area->go_type == SUBTITLE_CANVAS)
                {
                    if(area->area_tag != NULL)
                        FreeOSDArea(area->area_tag); 
                }
                else if(area->go_type == FINGERPRINT_CANVAS)
                {
                        if(area->mem_tag != NULL)
                            CMIMemoryRelease(&area->mem_tag); /*Freeing the fingerprint bitmap pointer*/       
                        if(area->area_tag != NULL)
                               APIDavinci_DestroyCanvas((DavinciCanvas**)&area->area_tag); /*Freeing the fingerprint canvas*/
                }
            }
            else
            {
                /* Free only area, but not canvas */
                /* Canvas will be freed by iApp */
                if(area->go_type == SUBTITLE_CANVAS)
                {
                    if(area->area_tag != NULL)
                    {
                        AreaListWaitOnSemaphore();
                        da = GetAreaPointer(area->area_tag);
                        DeleteFromAreaList(area->area_tag);
                        AreaListReleaseSemaphore();
                        APIPseudoFree(da);
                    }
                }
                else if(area->go_type == FINGERPRINT_CANVAS)
                {
                    CMIMemoryRelease(&area->mem_tag);
                }
            }    
        }
        else /* GraphicObject has not yet been sent, so free the area 
                including canvas                                             */
        {
            area->mem_owned = FALSE;
            if(area->go_type == SUBTITLE_CANVAS)
                FreeOSDArea(area->area_tag); 
            else if(area->go_type == FINGERPRINT_CANVAS)
            {
                if(area->mem_tag != NULL)
                    CMIMemoryRelease(&area->mem_tag);       
                if(area->area_tag != NULL)
                       daVinci3_DestroyCanvas(LGClientID, (hDavinciCanvas *)&area->area_tag); 
            }

        }
        
        area->go_tag = NULL;              /* free up graphic_object 'slot' */
    }
    
    if(retstate != OK)
    {
        DBG((CVR_MJR, MOD_STT,"GuiRemoveGraphicObject: Graphic Object NOT FOUND: Tag:%#x. Suggestion: Please verify whether it has alrady removed while displaying composite GraphicObject\n",go_tag));
    }
    else
    {
        DBG((CVR_FRQ, MOD_STT,"GuiRemoveGraphicObject: Graphic Object Removed: Tag:%#x\n",go_tag));
    }
    return retstate;
}
#endif /* GRAPHICS_NATIVE_FP */

/*****************************************************************************
 *
 *  Function Name : GuiGetGraphicObject
 *  Description   : Retrieve a pointer to a graphic_object given the area_tag 
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *  Modifies      : 
 *  Returns       : a pointer to the graphic_object referenced by the tag
 *    
 *****************************************************************************/
 
GRAPHIC_OBJECT_FP *GuiGetGraphicObject(TAG goTag)
 {  

    GRAPHIC_OBJECT_FP *temp = NULL; 
    BOOLEAN found = FALSE;
    USHORT count = 0;

    for (count = 0; count < MAX_NUM_GRAPHIC_OBJECTS && goTag != NULL; count++)
    {
        temp = &go_list[count];
        if (temp->go_tag == goTag)
        {   
            found = TRUE;
            break;
        }
    } 
    if (found != TRUE)
    {
        temp = NULL;
    }
    return temp;
 } 

/*****************************************************************************
 *
 *  Function Name : CORE_GuiGetGraphicObjectMemory
 *  Description   : Retrieve the memory tag of a graphic_object given the area_tag
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *  Modifies      : 
 *  Returns       : a pointer to the memory tag.
 *    
 *****************************************************************************/
void *CORE_GuiGetGraphicObjectMemory(TAG go_tag)
{

    return GuiGetGraphicObjectMemory(go_tag);

}


/*****************************************************************************
 *
 *  Function Name : GuiGetGraphicObjectMemory
 *  Description   : Retrieve the memory tag of a graphic_object given the area_tag 
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *  Modifies      : 
 *  Returns       : a pointer to the memory tag.
 *    
 *****************************************************************************/

static void *GuiGetGraphicObjectMemory(TAG go_tag)
{

   GRAPHIC_OBJECT_FP * temp = GuiGetGraphicObject(go_tag);
   void * rp = NULL;

   if(temp != NULL)
   {
      rp = temp->mem_tag;
   }
   return rp;
}
/*This is for subtitle manual mode*/
static STATUS GenerateBitmapCanvas(GRAPHIC_OBJ_TYPE go_type,GRAPHIC_OBJECT_FP *go_area)
{

    STATUS rc = OK;
    BITMAP bitmap;
    OSDYUVCOLOUR *palette;
    USHORT numColours = go_area->properties.num_colours;
    UBYTE * paletteLookup = APIMalloc(numColours);
    UBYTE *bitmapData = NULL;
    DavinciCanvas *canvas;

    DBG((CVR_API,MOD_STT," GenerateBitmapCanvas enter GoType:0x%x GoArea:0x%x",go_type,go_area ));

    /* Lock the CMM memory for the bitmap data */
    bitmapData = daVinciHEAP_lock(go_area->mem_tag);

    palette                  = (OSDYUVCOLOUR *)bitmapData;
    /* Build up the bitmap image structure */
    bitmap.width          = go_area->osdarea.width;
    bitmap.height         = go_area->osdarea.height;
    bitmap.bits_per_pixel = go_area->properties.bits_per_pixel;
    bitmap.compression    = BMP_CMPR_NONE;
    bitmap.data           = bitmapData + (sizeof(OSDYUVCOLOUR) * numColours);

    rc = GenerateColorMap(palette, paletteLookup, numColours);
    if(rc == OK)
    {
        BITMAP_IMAGE bitmap_image = {
                                BITMAP_IMAGE_NDS_PREFIX_TYPE,
                                BITMAP_IMAGE_NDS_BITMAP_TYPE,
                                NULL,
                                SF_1_1,
                                NULL
                                };
        bitmap_image.colour_map = (const UBYTE *)paletteLookup;
        bitmap_image.bm = &bitmap;

        rc = APIDavinci_CreateCanvasFromImageData((UBYTE *)"DYNAMIC_MEMORY", (UBYTE *)&bitmap_image, sizeof(BITMAP), &canvas);

        /*area_tag in case of finger printing is used to store and forward the canvas memory.
        The canvas memory is associated with the area_tag here */        
        go_area->area_tag = (TAG)canvas;
    }
	DBG((CVR_API,MOD_STT," GenerateBitmapCanvas exit rc0x%x",rc ));
    return rc;
  
}

static STATUS GenerateColorMap(OSDYUVCOLOUR *input, UBYTE *output, uint16_t numColours)
{

    STATUS rc = NOT_OK;
    uint16_t i;
    uint32_t palette_index;
    uint32_t argb;
    OSDRGBCOLOUR rgba= {0,0,0,0};

    /* For each YUV palette entry */
    for (i = 0; i < numColours; i++)
    {
        /* Convert to RGB */
        APIYuv2Rgb(&input[i], &rgba);
        argb = ((input[i].transp)<<24) | ((rgba.r)<<16) | ((rgba.g)<<8) | (rgba.b);

        /* Find a closest colour match in the currently loaded palette */
        rc = daVinci3_GetGlobalPaletteIndexForColor(LGClientID, argb, (uint32_t *)&palette_index);

        output[i] = palette_index;
    }
    return rc;
   
}

/*  *********************************************************
    Semaphore operations for GraphicObjects synchronization. 
    Used by subtitles & fingerprinting 
    *********************************************************/
/*  Take Graphic Object Semaphore                           */

uint32_t LGGraphicObject_SemPend(void)
{
    UBYTE err;
    if(go_semaphore == NULL)
    {
        /* Create the semaphore only once */
        go_semaphore   =  OSSemCreate(1);
    }
    OSSemPend(go_semaphore, OS_NO_TIMEOUT, &err);
    return (uint32_t)err;   
}

/* Release Graphic Object Semaphore */
uint32_t LGGraphicObject_SemRelease(void) 
{
    OSSemPost(go_semaphore);
    return (uint32_t)OK;   
}


/*********************************************************************************************
   If the area is created by the App task, then application can free it  else it is the responsibility of the particular task.
   The below function returns true if Graphic Object area is not created by Application Task. 
**********************************************************************************************/

BOOLEAN isGraphicObjectArea( LGDavinciArea *da )
{
    BOOLEAN errorcode=TRUE;
    if( da !=NULL && da->task_id == APP_PRIORITY)
    {
        errorcode = FALSE;
    }
    return errorcode;
}


/* ######################## NATIVE LAYER SUPPORT ########################*/
/* ######################## NATIVE LAYER SUPPORT ########################*/


/*****************************************************************************
 *
 *  Function Name : APIGetGraphicObjectData
 *  Description   : Retrieves the data associated with the specified graphic
 *                : object, provided that the CMM block has not yet been
 *                : released.
 *
 *  Arguments In  : go_tag         - the graphic_object's 'index'
 *  Modifies      : go_data        - a struct containing bitmap data
 *  Returns       : status         - OK or NOT_OK 
 *    
 *****************************************************************************/
STATUS APIGetGraphicObjectData(TAG go_tag, GRAPHIC_OBJ_DATA *go_data)
{
    STATUS rc = OK ;
    rc = GetFPGraphicObjectData(go_tag, go_data) ;
    if (rc == NOT_OK)
    {
        /* It's not a FP object it is ST object */
        return (Subtitle_GetObjectData(go_tag, go_data));
    }
    return rc ;
}

static STATUS GetFPGraphicObjectData(TAG go_tag, GRAPHIC_OBJ_DATA *go_data)
{

    GRAPHIC_OBJECT_FP *area=NULL;
    STATUS retstate = NOT_OK;
    LGDavinciArea  *da= NULL;

    DBG((CVR_API,MOD_FP,"GetFPGraphicObjectData enter TAG:0x%x", go_tag ));

    LGGraphicObject_SemPend();

    if ((area = GuiGetGraphicObject(go_tag)) != NULL)  /* if area_tag exists */
    {
        if (area->mem_owned == TRUE)
        {
            area->mem_owned      = FALSE;
            go_data->x           = area->osdarea.x_start;
            go_data->y           = area->osdarea.y_start;
            go_data->height      = area->osdarea.height;
            go_data->width       = area->osdarea.width;

            if(area->go_type == FINGERPRINT_CANVAS)
            {
                go_data->x = (USHORT)((go_data->x * daVinci3_GetCurrentOSDWidth()) / SD_SCREEN_WIDTH_720);
                go_data->y = (USHORT)((go_data->y * daVinci3_GetCurrentOSDHeight()) / GenUtil_getSDHeight()); 
                
                retstate = GenerateBitmapCanvas(FINGERPRINT_CANVAS,area);

                if ( retstate == OK )
                {
                    /*if the go_type is FINGERPRINT_CANVAS area_tag holds the CANVAS memory */
                    go_data->datatag     = area->area_tag;
                    memcpy(&go_data->properties, &area->properties, sizeof(GRAPHIC_OBJ_PROPS)); 
                    /* Canvas should be destroyed by the iApp */
                }
#ifdef GRAPHICS_FP_POLL_MODEL                
                APICaFingerprintDisplayEventProcessed();                    
#endif  /* GRAPHICS_FP_POLL_MODEL */
            }
            else if(area->go_type == SUBTITLE_CANVAS)
            {
                da = (LGDavinciArea *)LGGetAreaPointer(area->area_tag);
                if(da != NULL && da->canvas != NULL)
                {
                    go_data->datatag     = (TAG)da->canvas;
                    memcpy(&go_data->properties, &area->properties, sizeof(GRAPHIC_OBJ_PROPS)); 
                    /* Canvas should be destroyed by the iApp */
                    retstate = OK;
                }
                else
                {
                    /* Revert back the tamperings done so far */
                    area->mem_owned = TRUE;
                }
            }
           
        }    
        else
        {
             DBG((CVR_ERR,MOD_FP,"ERROR: APIGetGraphicObjectData: Memory is not owned by Graphics to send it to application, tag:%#x\n",go_tag));
        }
        
    }
    else
    {
         DBG((CVR_ERR,MOD_FP,"ERROR: APIGetGraphicObjectData: GO NOT FOUND, tag:%#x\n",go_tag));
    }
    
    LGGraphicObject_SemRelease();
	DBG((CVR_API,MOD_FP,"GetFPGraphicObjectData exit retstate:%d", retstate ));
    return retstate;
}


/*****************************************************************************
 *
 *  Function Name : APIGetNumberOfGraphicObjects
 *  Description   : This function enquires about the number of
 *                              graphic objects present within a composite
 *                              graphic object.
 *
 *  Arguments In  : comp_go_tag       - the graphic_object's 'index'
 *                                   num_objects        -output of number of objects
 *  Modifies      : num_objects
 *  Returns       : status         - OK or ERROR or PARAMETER_ERROR
 *
 *****************************************************************************/


STATUS APIGetNumberOfGraphicObjects(TAG comp_go_tag, USHORT* num_objects)
{
    DBG((CVR_ERR, MOD_STT, "APIGetNumberOfGraphicObjects not supported \n"));
    return ERR_DAVINCI_NOT_SUPPORTED ;
}

/*****************************************************************************
 *  Function Name : GuiRePositionGraphicObject
 *  Description   : This API moves the graphicsObject to a new  location on the screen
 *
 *  Arguments In  : goTag - the graphic_object's 'index'.
 *                  dx, yy - is the destination location where the graphics object to be moved.
 *  Returns       : status - OK or ERROR or PARAMETER_ERROR
 *****************************************************************************/
 STATUS GuiRePositionGraphicObject(TAG goTag, SHORT dx, SHORT dy)
 {
    return Subtitle_RePositionGraphicObject(goTag, dx, dy);
 }

/*****************************************************************************
 *  Function Name : GuiMoveBlockWithInGraphicObjectAndFillColor
 *  Description   : This API moves the block in a Graphics object to
 *					with in the object and fills the block that has been moved with given color.
 *
 *  Arguments In  : goTag - the graphic_object's 'index'.
 *                  sx, sy, sw, sh - is the area/block of the graphics object to be moved.
 *					dx, dy - is destination location location, where the specified block has  to be moved.
 *					color -  the color to be filled in the moved area
 *  Returns       : status - OK or ERROR or PARAMETER_ERROR
 *****************************************************************************/
 STATUS GuiMoveBlockWithInGraphicObjectAndFillColor(TAG goTag, SHORT sx, SHORT sy, USHORT sw, USHORT sh, SHORT dx, SHORT dy, ULONG color)
 {
    return Subtitle_MoveBlockWithInObjectAndFillColor(goTag, sx, sy, sw, sh, dx, dy, color);
 }
/*****************************************************************************
 *  Function Name : GuiFillRectInGraphicObject
 *  Description   : This API fills the block with specified color.
 *
 *  Arguments In  : goTag - the graphic_object's 'index'.
 *                  sx, sy, sw, sh - is the area/block of the graphics object to be filled with color.
 *					color -  the color to be filled in the specified area.
 *  Returns       : status - OK or ERROR or PARAMETER_ERROR
 *****************************************************************************/
 STATUS GuiFillRectInGraphicObject(TAG goTag, SHORT sx, SHORT sy, USHORT sw, USHORT sh, ULONG color)
 {
	return Subtitle_FillRectInObject(goTag, sx, sy, sw, sh, color);
 }
/*****************************************************************************
 *  Function Name : GuiGetStringWidth
 *  Description   : This API gives/returns the string width for given font details and input string.
 *
 *  Arguments In  : FONT_FORMAT_TRUECOLOUR *fontFormat - contains the details of the font(font, point size, font style, etc.).
 *                  UBYTE* string - input string, for which width has to be calucuated.
 *					USHORT *width - width of the string.
 *  Returns       : status - OK or ERROR or PARAMETER_ERROR
 *****************************************************************************/
 STATUS GuiGetStringWidth(FONT_FORMAT_TRUECOLOUR *fontFormat, UBYTE* string , USHORT *width)
 {
	return Subtitle_GetStringWidth(fontFormat, string, width);
 }
/*****************************************************************************
 *  Function Name : GuiGetFontHeight
 *  Description   : This API gives/returns the maximun height of the font for the given pointsize
 *
 *  Arguments In  : FONT_FORMAT_TRUECOLOUR *fontFormat - contains the details of the font(font, point size, font style, etc.).
 *					USHORT *height - holds the maximum height of the font for a given pointsize.
 *  Returns       : status - OK or ERROR or PARAMETER_ERROR
 *****************************************************************************/
 STATUS GuiGetFontHeight(FONT_FORMAT_TRUECOLOUR *fontFormat, USHORT *height)
 {
	return Subtitle_GetFontHeight(fontFormat, height);
 }
/*****************************************************************************
 *  Function Name : GuiHideGraphicObject
 *  Description   : This API hides the Graphic object
 *
 *  Arguments In  : goTag - the graphic_object's 'index'.
 *  Returns       : status - OK or ERROR or PARAMETER_ERROR
 *****************************************************************************/
 STATUS GuiHideGraphicObject(TAG goTag)
 {
	return Subtitle_HideObject(goTag);
 }
/*****************************************************************************
 *  Function Name : GuiSetGraphicObjectZOrder
 *  Description   : This API sets the z-order/priority to the Graphic object.
 *					This is usefull if Graphic objects are overlapping
 *
 *  Arguments In  : goTag - the graphic_object's 'index'.
 *					BYTE zOrder
 *  Returns       : status - OK or ERROR or PARAMETER_ERROR
 *****************************************************************************/
 STATUS GuiSetGraphicObjectZOrder(TAG goTag, BYTE zOrder)
 {
    return Subtitle_SetZOrder(goTag, zOrder);
 }

#ifdef GRAPHICS_FP_POLL_MODEL
/*  *********************************************************
    Semaphore for fingerprint data synchronization between apptask and casmtask. 
    it is used only for fingerprint only
    *********************************************************/
/*  Take Fingerprint Semaphore                           */
uint32_t Fingerprint_SemPend(void)
{
    UBYTE err;
    if(FP_semaphore == NULL)
    {
        /* Create the semaphore only once */
        FP_semaphore   =  OSSemCreate(1);
        if(FP_semaphore == NULL)
        {
            DBG((CVR_ERR, MOD_STT,"FATAL: Semaphore creation failed in function Fingerprint_SemPend"));       
            return ERR_DAVINCI_SYSTEM_ERROR;
        }
    }
    OSSemPend(FP_semaphore, OS_NO_TIMEOUT, &err);
    return (uint32_t)err;
    
}

/* Release Graphic Object Semaphore */
uint32_t Fingerprint_SemRelease(void) 
{
    OSSemPost(FP_semaphore);
    return (uint32_t)OK;
}
/*****************************************************************************
 *
 *  Function Name : CORE_GetFingerprintData
 *  Description   : Gives the information about FP depends on DISPLAY/REMOVE request
 *                : it is used by APPTASK to handle FP event
 *
 *  Arguments OUT  : GRAPHICS_FPDATA - contains FP information
 *     
 *    
 *****************************************************************************/
void CORE_GetFingerprintData(GRAPHICS_FPDATA *fpData)
{
    Fingerprint_SemPend();
    if(displayFPData.pending == TRUE && fpState == NO_FINGERPRINT)
    {
        *fpData = displayFPData;
        fpState = FINGERPRINT_IN_DISPLAY;
        displayFPData.pending = FALSE;
        displayFPData.goPayload.go_tag = 0;
        displayFPData.goPayload.go_type= 0;
        displayFPData.eventType = 0;
    }
    else if(removeFPData.pending == TRUE && fpState == FINGERPRINT_IN_DISPLAY)
    {
        *fpData = removeFPData;
        fpState = NO_FINGERPRINT;
        removeFPData.pending   = FALSE;
        removeFPData.goPayload.go_tag = 0;
        removeFPData.goPayload.go_type = 0;
        removeFPData.eventType = 0;
    }
    else 
    {
        fpData->pending   = FALSE;
        fpData->goPayload.go_tag = 0;
        fpData->goPayload.go_type = 0;
        fpData->eventType = 0;
    }
    Fingerprint_SemRelease();
}
#endif  /* GRAPHICS_FP_POLL_MODEL */

#ifdef GRAPHICS_NATIVE_FP
STATUS GeneratePlaneFPCanvas(uint8_t* driverType, GRAPHIC_OBJECT_FP *go)
{
    STATUS rc = OK;
    BITMAP bitmap = {0};
    OSDYUVCOLOUR *palette = NULL;
    USHORT numColours = go->properties.num_colours;
    uint32_t * colorLookup = NULL;
    UBYTE *bitmapData = NULL;
    uint32_t osdFormat = 0;
    int32_t bpp = 0, i = 0;
    hDavinciCanvas fpCanvas = NULL;
    BITMAP_IMAGE bitmap_image = {BITMAP_IMAGE_NDS_PREFIX_TYPE, BITMAP_IMAGE_NDS_BITMAP_TYPE,NULL,SF_1_1,NULL};

    DBG((CVR_API,MOD_FP,"GeneratePlaneFPCanvas: Enter - GoArea:%#x\n",go ));

    daVinci2D_GetOSDFormat(&osdFormat);
    bpp = daVinci2D_GetBytesPerPixel(osdFormat);
    colorLookup = daVinciHEAP_allocate((numColours* 4),DAVINCI_HEAP_USER_LEGACY);

    /* Lock the CMM memory for the bitmap data */
    bitmapData = daVinciHEAP_lock(go->mem_tag);
    palette       = (OSDYUVCOLOUR *)bitmapData;

    bitmap.width    = go->osdarea.width;
    bitmap.height     = go->osdarea.height;
    bitmap.bits_per_pixel = go->properties.bits_per_pixel;
    bitmap.compression  = BMP_CMPR_NONE;
    bitmap.data      = bitmapData + (sizeof(OSDYUVCOLOUR) * numColours);

    bitmap_image.colour_map = (const UBYTE *)colorLookup;
    bitmap_image.bm = &bitmap;

    daVinci3_CreateCanvas(LGClientID, (char *)driverType, 0, 0,go->osdarea.width, go->osdarea.height, &fpCanvas);

    if(bpp == 1)
    {
        rc = GenerateColorMap(palette, (UBYTE *)colorLookup, numColours);
        daVinci3_DrawImage(LGClientID, fpCanvas, (uint8_t *)&bitmap_image, sizeof(BITMAP), 0, 0, go->osdarea.width, go->osdarea.height,
                                                                                            BLITMODE_DECODER_DEFAULT);
    }
    else
    {
        for (i = 0; i < numColours; i++)
        {
            uint32_t ayuv = 0, argb = 0;
            ayuv = (palette[i].transp << 24) | (palette[i].y << 16) | (palette[i].u << 8) | palette[i].v;
            argb = daVinci3_AYUV2ARGB(ayuv);
            colorLookup[i] = argb;
            DBG((CVR_MJR,MOD_FP,"GeneratePlaneFPCanvas: argb = 0x%x",argb));
        }
        daVinci3_DrawImage(LGClientID, fpCanvas, (uint8_t *)&bitmap_image, sizeof(BITMAP), 0, 0, go->osdarea.width, go->osdarea.height,
                                                                                        BLITMODE_BITMAPDECODER_LOCAL_PALETTE_AS_COLORMAP);
    } 
    go->area_tag = (TAG)fpCanvas;
    if(colorLookup != NULL)
    {
        daVinciHEAP_free(colorLookup);
    }
    DBG((CVR_API,MOD_FP, "GeneratePlaneFPCanvas: Exit rc=%d",rc ) );
    return rc;

}
#endif  /* GRAPHICS_NATIVE_FP */

STATUS daVinciFingerPrintRender(void)
{
    GRAPHIC_OBJECT_FP *area = NULL; 
    FpParameters *fp_parameters = NULL;
    STATUS retState = ERR_DAVINCI_FAILED;
    DBG((CVR_API,MOD_FP,"daVinciFingerPrintRender: Enter"));    

    LGGraphicObject_SemPend();
    fp_parameters = getFPParameters();
    if ((area = GuiGetGraphicObject(fp_parameters->goTag)) != NULL)
    {
        if(area->fp_scrollable == FALSE)
        {
            retState = FingerPrint_Renderer();
        }
#ifdef FEATURE_ANIMAGIK_V3
        else
        {
            retState = FingerPrint_Anim_Renderer();
        }
#endif /*FEATURE_ANIMAGIK_V3*/
    }
    if(retState != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR,MOD_FP,"daVinciFingerPrintRender: Exit - retState = %d ",retState));
    }
    LGGraphicObject_SemRelease();

    return retState;
}

STATUS daVinciFingerPrintSetSafeArea(FingerprintSafeArea *fpSafeareaData)
{
    STATUS retState = ERR_DAVINCI_FAILED;
    DBG((CVR_API,MOD_FP,"daVinciFingerPrintSetSafeArea: Enter"));    

    LGGraphicObject_SemPend();
    retState = FingerPrint_SetSafeArea(fpSafeareaData);
    if(retState != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR,MOD_FP,"daVinciFingerPrintSetSafeArea: Exit - retState = %d ",retState));
    }
    LGGraphicObject_SemRelease();

    return retState;
}

int32_t APIDavinci_GetCurrentSubtitleDisplayState()
{
    uint32_t retStatus = 0;

    retStatus = Subtitle_GetCurrentStatus();    

    DBG((CVR_ERR,MOD_FP,"APIDavinci_GetCurrentSubtitleDisplayState: Exit - retState = %d ",retStatus));

    return retStatus;

}

