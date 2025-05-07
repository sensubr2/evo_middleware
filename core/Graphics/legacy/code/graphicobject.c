/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  da Vinci 3
*  Task/Module Name    :  GUI/GFX
*  File Name           :  graphicobject.c
*  Author              :  
*  Creation Date       :  
*
*  Description         :  This file provides a range of dummy OSD creation and
*                      :  manipulation routines for use with a Java EPG, which
*                      :  prevents the core from claiming OSD areas. GO stands
*                      :  for Graphic Object.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.4  $$Author:   janakiramr  $$Date:   Jul 12 2007 19:31:12  $
*
******************************************************************************/

#include <string.h>
#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apievent.h"
#include "ucos.h"
#include "coretask.h"
#include "cmi_cmm.h"
#include "coregui.h"
#include "ca_core.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "davinci2d.h"
#include "davinciglob.h"
#include "davinciheap.h"
#include "genutil.h"
#ifdef GRAPHICS_FP_POLL_MODEL
#include "apicagen.h"
#endif  /* GRAPHICS_FP_POLL_MODEL */

#ifndef SUBTITLE_DEBUG
#define SUBTITLE_DEBUG(x)   
#endif

#define MAX_SUBTITLE_OBJECTS   (5)
#define SD_SCREEN_WIDTH_720 720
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

typedef struct graphic_object
{          
    GRAPHIC_OBJ_PROPS properties;    /* colour depth, num colours, num bitmaps */
    OSDAREA           osdarea;       /* Contains coords, colour depth, etc. */
    GRAPHIC_OBJ_TYPE  go_type;       /* Either subtitle or fingerprint */
    TAG               go_tag;        /* Unique identifier */
    TAG               mem_tag;       /* Deprecated: Pointer to CMM tag for the palette + bitmap */
    BOOLEAN           sent;          /* Has the bitmap been sent to the EPG yet */
    BOOLEAN           mem_owned;     
    TAG               area_tag;      /* Holds the area tag where the subtitles are drawn */
} GRAPHIC_OBJECT;

typedef struct
{
    UBYTE num_objects;
    TAG go_tag[MAX_SUBTITLE_OBJECTS];
}COMPOSITE_GRAPHIC_OBJECT;
/* static variables */

static COMPOSITE_GRAPHIC_OBJECT subtitle_regions = {0, {NULL, NULL, NULL, NULL, NULL}};
static ULONG area_counter = 0;   /* used to generate a unique area_tag */
static GRAPHIC_OBJECT go_list[MAX_NUM_GRAPHIC_OBJECTS];

/* Semaphore for GraphicObjects synchronization. Used by subtitles & fingerprinting */
static OS_EVENT *go_semaphore=NULL;
#ifdef GRAPHICS_FP_POLL_MODEL
/*semaphore for fingerprint data synchronization between apptask and casmtask*/
static OS_EVENT *FP_semaphore=NULL; 
static GRAPHICS_FPDATA displayFPData = {FALSE,{0},0},removeFPData = {FALSE,{0},0};
static UBYTE fpState = NO_FINGERPRINT;
#endif  /* GRAPHICS_FP_POLL_MODEL */

GRAPHIC_OBJECT *GuiGetGraphicObject(TAG go_tag);
STATUS GuiCheckGraphicObject(const OSDAREA *osdarea);
STATUS GuiAddGraphicObjectToList(const OSDAREA *new_info, TAG *go_tag, 
                          USHORT num_colours, GRAPHIC_OBJ_TYPE go_type);
STATUS GuiSetGraphicObjectArea(TAG go_tag, TAG area_tag );
STATUS GuiGetGraphicObjectArea(TAG go_tag, TAG *tag );

extern STATUS FreeOSDArea(TAG area_tag);
extern BOOLEAN DeleteFromAreaList(TAG area_tag);

static STATUS GenerateColorMap(OSDYUVCOLOUR *input, UBYTE *output, uint16_t numColours);
static STATUS GenerateBitmapCanvas(GRAPHIC_OBJ_TYPE go_type,GRAPHIC_OBJECT *go_area);

/*  Semaphore operations for GraphicObjects synchronization. 
    Used by subtitles & fingerprinting                         */
extern STATUS APIDavinci_DestroyCanvas( DavinciCanvas **canvas );
extern STATUS APIDavinci_GetColourDepth( COLOUR_DEPTH *colour_depth);
extern STATUS APIDavinci_CreateCanvasFromImageData( UBYTE *driverName, UBYTE *imageData,
                                                    LONG imageDataLen, DavinciCanvas **returnResult ); 
extern int32_t  cdi_getosdformat(uint32_t  *osdformat);   

static uint32_t LGGraphicObject_SemPend(void);
static uint32_t LGGraphicObject_SemRelease(void);
#ifdef GRAPHICS_FP_POLL_MODEL
static uint32_t Fingerprint_SemPend(void);
static uint32_t Fingerprint_SemRelease(void);
#endif  /* GRAPHICS_FP_POLL_MODEL */
static void GuiAddSimpleGraphicObjectToListFromParms(TAG * object, USHORT * parms);
void *GuiGetGraphicObjectMemory(TAG go_tag);
static STATUS DrawMultiTextFontTrueColor(TAG go_tag, USHORT x, USHORT y, USHORT height, USHORT width, 
                         const FONT_FORMAT_TRUECOLOUR *f_format, USHORT lm, USHORT rm,
                         USHORT tm, USHORT bm, const UBYTE *string);

static STATUS RemoveGraphicObject(TAG go_tag);
static STATUS DisplayGraphicObject(TAG go_tag);
static STATUS DisplayCompositeGraphicObject(void);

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
    GRAPHIC_OBJECT *area;
    USHORT count;        
    LGGraphicObject_SemPend();
    for (count = 0; count < MAX_NUM_GRAPHIC_OBJECTS; count++)
    {
        area = &go_list[count];

        if ( ( area->go_tag != NULL ) && ( area->go_type == SUBTITLE_CANVAS ) )
        {
            RemoveGraphicObject ( area->go_tag );
            area->go_tag = NULL;
        }
    }
    LGGraphicObject_SemRelease();
    return OK;
}


/*****************************************************************************
 *
 *  Function Name : clearAllGraphicObjects
 *  Description   : Clears the used graphic objects from the pool.
                    This API will be called as a part of Graphic close 
                    down sequence. 
                    As part of close down engine all dynamic canvas are destroyed 
                    Hence CASM/subtitle task when requests to remove object 
                    which is in scope of CASM/SUBTITLE(task) 
                    will lead to crash.
 *
 *  Arguments In  : NONE
 *  Modifies      : 
 *  Returns       : status    - void
 *    
 *****************************************************************************/

void clearAllGraphicObjects(void)
{
    GRAPHIC_OBJECT *area = NULL ;
    USHORT count = 0 ;  
    
    LGGraphicObject_SemPend();
    for (count = 0; count < MAX_NUM_GRAPHIC_OBJECTS; count++)
    {
        area = &go_list[count];

        if ( area->go_tag != NULL )  
        {
            RemoveGraphicObject ( area->go_tag );
            area->go_tag = NULL;
        }
    }
    LGGraphicObject_SemRelease();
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
void GuiAddSimpleGraphicObjectToListFromParms(TAG * object, USHORT * parms)
{
      OSDAREA osdarea;

      osdarea.width   = parms[0];
      osdarea.height  = parms[1];
      osdarea.x_start = parms[2];
      osdarea.y_start = parms[3];

      osdarea.palette = (OSDYUVCOLOUR*)&f_fingerprint_colour_lookup[0];
      osdarea.c4_16   = FOUR_COLOURS;
             
      /* Create object */
      GuiAddGraphicObjectToList(&osdarea, object, 2, FINGERPRINT_CANVAS);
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
void CORE_GuiAddSimpleGraphicObjectToListFromParms(TAG * object, USHORT * parms)
{
    GuiAddSimpleGraphicObjectToListFromParms(object, parms);
}

/*****************************************************************************
 *
 *  Function Name : GuiCreateGraphicObject
 *  Description   : The top level function for creating a new graphic_object.
 *                : Uses the subsidiary functions to 
 *
 *  Arguments In  : *osdarea  - pointer to the basic area parameters
 *                : *go_tag   - pointer to the tag for the newly created object
 *                : num_colours - the number of colours defined in the palette
 *                : go_type   - indicates if subtitle or fingerprint
 *  Modifies      : 
 *  Returns       : status    - OK or NOT_OK (for now)
 *    
 *****************************************************************************/
STATUS GuiCreateGraphicObject(const OSDAREA *osdarea, TAG *go_tag, 
                          USHORT num_colours, GRAPHIC_OBJ_TYPE go_type)
{
    STATUS retstate= OK;

    /*Graphics doesn't use SUBTITLE anymore. So the type is remapped.*/
    if(go_type == SUBTITLE)
        go_type = SUBTITLE_CANVAS;
    
    retstate = GuiAddGraphicObjectToList(osdarea, go_tag, num_colours, go_type);
    return retstate;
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
STATUS GuiAddGraphicObjectToList(const OSDAREA *new_info, TAG *go_tag, 
                          USHORT num_colours, GRAPHIC_OBJ_TYPE go_type)
{
    GRAPHIC_OBJECT *new_area;  /* points to the newly allocated graphic_object, if successful */
    BOOLEAN found = FALSE;     /* TRUE if free item found       */
    STATUS retstate = OK;     /* return status of the function */ 
    USHORT count;              /* simple loop counter           */
    static USHORT offset = 0;  /* starts search at next free position each time */
    OSDAREA osd_area;
    STATUS status = OK ;
    OSDYUVCOLOUR *palette = NULL;

     DBG((CVR_FRQ, MOD_STT, "INFO: GuiAddGraphicObjectToList GoTag:%#x NoColor:%d Type:%d\n",
                            go_tag,
                            num_colours,
                            go_type ) );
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
        memset(new_area, 0, sizeof(GRAPHIC_OBJECT));   /* wipe over any previous area info */
        memcpy(&new_area->osdarea, new_info, sizeof(OSDAREA)); /* write osdarea info */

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
            DBG((CVR_ERR, MOD_STT,"ERROR: GuiAddGraphicObjectToList: Unable to allocate memory for Palette\n"));
        }
        new_area->go_tag     = (TAG)area_counter; 
        new_area->go_type    = go_type;
        new_area->sent       = FALSE;
        new_area->mem_owned  = FALSE;


        new_area->properties.bits_per_pixel = (go_type == FINGERPRINT_CANVAS) ? BPP1 : BPP8;
        new_area->properties.num_colours    = num_colours;
        new_area->properties.num_bitmaps    = 1; /* fixed at 1 bitmap for now */
        new_area->properties.period_ms        = 0; /* unused when 1 bitmap */
        
        /* Create the dynamic area */
        osd_area.x_start = 0;
        osd_area.y_start = 0;

        if(go_type == FINGERPRINT_CANVAS)
        {
            status = CMIMemoryRequest(&new_area->mem_tag, 
                                          NO_DISCARD,
                                          (size_t)((new_area->osdarea.height * new_area->osdarea.width)
                                          + (num_colours * sizeof(OSDYUVCOLOUR))));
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
            DBG((CVR_ERR, MOD_STT,"ERROR: GuiAddGraphicObjectToList: Canvas (Area) (wxh= %dx%d) creation fails\n",(int)osd_area.x_start,(int)osd_area.y_start));
        }
    }    
    else
    {
        DBG((CVR_ERR, MOD_STT,"ERROR: GuiAddGraphicObjectToList: SLOT NOT FOUND  \n"));
        retstate = NOT_OK;
    }
    LGGraphicObject_SemRelease();
    if(retstate != OK)
    {
         DBG((CVR_ERR, MOD_STT,"ERROR: GuiAddGraphicObjectToList: FAILED  \n"));
    }
    return (retstate);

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
    GRAPHIC_OBJECT *area = NULL;
    STATUS retstate = NOT_OK;   /* return status */
        
     DBG((CVR_FRQ, MOD_STT,"INFO: GuiClearGraphicObject TAG:%#x BG_COLOR:%d\n",
                                    go_tag,
                                    bg_colour ));

    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
       /* Not applicable for fingerprinting*/
       if(area->go_type == FINGERPRINT_CANVAS)
               return NOT_OK;
       
       retstate = APIClearArea(area->area_tag, bg_colour); /* protected by semaphore */
    }
    return retstate;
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
    GRAPHIC_OBJECT *area = NULL;
    STATUS retstate = NOT_OK;   /* return status */

    DBG((CVR_FRQ, MOD_STT,"INFO: GuiClearGraphicObjectTrueColor TAG:%#x BG_COLOR:0X%X\n",
                                    go_tag,
                                    colourInARGB ));


    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
       /* Not applicable for fingerprinting*/
       if(area->go_type != FINGERPRINT_CANVAS)
       {
            retstate = APIClearAreaTrueColour(area->area_tag, colourInARGB);
       }
    }
    return retstate;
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
    GRAPHIC_OBJECT *area = NULL;
    STATUS  retstate = NOT_OK;
    ULONG   offset = 0;           /* holds an index to an offset in the output data buffer */
    USHORT  i = 0;               /* counter */

    BPP     bpp;
    int     number_of_colours = 0;
    OSDYUVCOLOUR *colour_palette = NULL;
    /* CQ-245258  */
    COLOUR_DEPTH colourDepth ;

    /* For colour look up */
    UBYTE clut[256]; /* Colour Lookup table */
    UBYTE *colour_map = NULL;
    uint32_t argb=0, palette_index=0;
    OSDRGBCOLOUR rgba= {0,0,0,0};
    /* CQ-245258  */
    uint32_t trueColor[256] ;
    
    DBG((CVR_FRQ, MOD_STT, "INFO: DrawGraphicObjectRow GoTag:%#x X:%d, Y:%d, W:%d\n",
                                    go_tag,
                                    x,
                                    y,
                                    width ));

    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
        /* get offset to location for start of data write */
        offset = (ULONG)area->properties.num_colours * sizeof(OSDYUVCOLOUR);   /* jump over palette */
        offset += (y * (ULONG)area->osdarea.width) + x;
        
        /* Note: the colour depth applies to the input data only */
        /* The output data is always 8BPP */
        switch (area->osdarea.c4_16)
        {
            case FOUR_COLOURS:
                bpp = BPP2;
                number_of_colours = 4;
                break;
            case SIXTEEN_COLOURS:
                bpp = BPP4;
                number_of_colours = 16;
                break;
            case TWO_FIVE_SIX_COLOURS:
                bpp = BPP8;
                number_of_colours = 256;
                break;
            default:
                bpp = BPP8;
                number_of_colours = 256;
                break;
        }
            
        if(NULL != (colour_palette = (OSDYUVCOLOUR *) area->osdarea.palette) )
        {
            /* CQ-245258  */
            APIDavinci_GetColourDepth ( &colourDepth);
            for(i=0; i<number_of_colours; i++)
            {
                if(colour_palette[i].transp == 0)
                {  
                    argb = 0x00000000;
                }
                else
                {
                    APIYuv2Rgb(&colour_palette[i], &rgba);
                    argb = ((colour_palette[i].transp)<<24) | ((rgba.r)<<16) | ((rgba.g)<<8) | (rgba.b);
                }    
                /* CQ-245258 */                
                if  ( ( colourDepth == SIXTEEN_BIT_COLOURS ) || ( colourDepth == THIRTYTWO_BIT_COLOURS) )
                {
                        /* Platform supports TRUE Color , hence do not refer to System/Custom pallet */
                        trueColor[i] = argb ; 
                }
                else
                {
                    daVinci3_GetGlobalPaletteIndexForColor(LGClientID, argb, &palette_index);
                    clut[i] = (UBYTE)palette_index;
                }
            }
            /* CQ-245258  */
            if  ( ( colourDepth == SIXTEEN_BIT_COLOURS ) || ( colourDepth == THIRTYTWO_BIT_COLOURS) )
            {
                colour_map = ( UBYTE * ) trueColor ;
            }                
            else 
            {
                colour_map = clut;
            }
        }
        retstate = LGDrawRow(area->area_tag,  x,  y,  width, indata, bpp, colour_map);
                
    }
    else
    {
        DBG((CVR_ERR, MOD_STT,"ERROR: GuiDrawGraphicObjectRow: FAILED Tag:%#x\n",go_tag));
        retstate = ERROR;
    }
    return retstate;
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
    STATUS s = ERROR;
    LGGraphicObject_SemPend();    
    s = DisplayGraphicObject(go_tag);
    LGGraphicObject_SemRelease();

    return s;
}

static STATUS DisplayGraphicObject(TAG go_tag)
{
    GRAPHIC_OBJECT *area = NULL;   /* will hold the info for the current graphic_object */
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
            /*clear the remove request if display request is pending and display 
            request will be overwrite with the new display request*/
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
#endif  /* GRAPHICS_FP_POLL_MODEL */
        retstate = OSQEasyPost(&payload, sizeof(PL_GRAPHIC_OBJECT_DISPLAY), APP_EV_QUEUE, 
                        SUB_TASK, APP_TASK, EV_GRAPHIC_OBJECT_DISPLAY);
        
        if ( retstate == OK )
        {
            area->sent = TRUE;
            DBG((CVR_FRQ, MOD_STT,"GuiDisplayGraphicObject: OSQEasyPost POSTED: Tag:%#x\n",go_tag));
        }
        else
        {
            DBG((CVR_MJR, MOD_STT,"GuiDisplayGraphicObject: OSQEasyPost FAILED: Tag:%#x\n",go_tag));
        }
    }
    else
    {
         DBG((CVR_MJR, MOD_STT,"GuiDisplayGraphicObject: Graphic Object NOT FOUND: Tag:%#x\n",go_tag));
    }
    
    return retstate;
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
    return GuiDisplayGraphicObject(go_tag);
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
    STATUS s = ERROR;
    
    LGGraphicObject_SemPend();
    s = RemoveGraphicObject(go_tag);
    LGGraphicObject_SemRelease();
    
    return s;
}

static STATUS RemoveGraphicObject(TAG go_tag)
{
    GRAPHIC_OBJECT *area = NULL;   /* will hold the info of the current graphic_object */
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
#endif  /* GRAPHICS_FP_POLL_MODEL */       
            OSQEasyPost(&payload, sizeof(PL_GRAPHIC_OBJECT_REMOVE),APP_EV_QUEUE,
                SUB_TASK, APP_TASK, EV_GRAPHIC_OBJECT_REMOVE);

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
                        if(da != NULL)
                        {
                            APIPseudoFree(da);
                        }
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
    return GuiRemoveGraphicObject(go_tag);
}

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
 GRAPHIC_OBJECT *GuiGetGraphicObject(TAG go_tag)
 {  
    GRAPHIC_OBJECT *temp = NULL; 
    BOOLEAN found = FALSE;
    USHORT count = 0;

    for (count = 0; count < MAX_NUM_GRAPHIC_OBJECTS && go_tag != NULL; count++)
    {
        temp = &go_list[count];
        if (temp->go_tag == go_tag) 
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
    GRAPHIC_OBJECT *temp;
    BOOLEAN found = FALSE;
    STATUS retstate = NOT_OK;
    USHORT count = 0;

    for (count = 0; count < MAX_NUM_GRAPHIC_OBJECTS; count++)
    {
        temp = &go_list[count];
        if (temp->go_tag == go_tag) 
        {   
            found = TRUE;
            break;
        }
    } 

    if (found == TRUE)
    {
        switch (temp->osdarea.c4_16)
        {
            case FOUR_COLOURS         : *bits_per_pixel = BPP2;
                    break;
            case SIXTEEN_COLOURS      : *bits_per_pixel = BPP4;
                    break;
            case TWO_FIVE_SIX_COLOURS : *bits_per_pixel = BPP8;
                    break;
            default                   : *bits_per_pixel = BPP8;
                    break;
        }
        retstate = OK;
    }
    return retstate;
 } 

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
    GRAPHIC_OBJECT *area=NULL;
    STATUS retstate = NOT_OK;
    LGDavinciArea  *da= NULL;

    DBG((CVR_FRQ, MOD_STT,"INFO: APIGetGraphicObjectData TAG:%#x\n", go_tag ));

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
                else
                {   /*Retain the ownership with Graphics,so that graphic object will be removed during RemoveGraphicObject() call*/ 
                    area->mem_owned = TRUE;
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
             DBG((CVR_ERR, MOD_STT,"ERROR: APIGetGraphicObjectData: Memory is not owned by Graphics to send it to application, tag:%#x\n",go_tag));
        }
        
    }
    else
    {
         DBG((CVR_ERR, MOD_STT,"ERROR: APIGetGraphicObjectData: GO NOT FOUND, tag:%#x\n",go_tag));
    }
    
    LGGraphicObject_SemRelease();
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
     STATUS status = PARAMETER_ERROR;
     if(num_objects != NULL)
     {
          if(comp_go_tag == &subtitle_regions)
          {
               *num_objects = subtitle_regions.num_objects;
               status = OK;
          }
          else
          {
               status = ERROR;
          }
     }
     return status;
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

void *GuiGetGraphicObjectMemory(TAG go_tag)
{
   GRAPHIC_OBJECT * temp = GuiGetGraphicObject(go_tag);
   void * rp = NULL;

   if(temp != NULL)
   {
      rp = temp->mem_tag;
   }
   return rp;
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

STATUS GuiGetGraphicObjectArea(TAG go_tag, TAG *tag )
{
    GRAPHIC_OBJECT * temp = GuiGetGraphicObject(go_tag);
    STATUS status = ERROR;

    if(temp != NULL && tag != NULL)
    {
        *tag = temp->area_tag;
        status = OK;
    }    
    return status;    
}


/* Draw Multi Text Font                                                                              */
/* Is responsible for breaking down multi-line text                                             */
/* into separate strings for single line drawing. Word fitting will be used (if defined in format)  */
/* Uses x, y, justification and margins to determine co-ordinates to locate at.                 */
/* Prototype                                                                                    */
/* STATUS DrawMultiTextFont(TAG area, USHORT x, USHORT y, USHORT height,                            */
/*            USHORT width, FONT_FORMAT *format, UBYTE *string);                                */
/* Parameters                                                                                   */
/* � area : the area to be drawn on.                                                            */
/* � x, y : start co-ordinates.                                                                 */
/* � height, width : x, y constraints for text                                                  */
/* � format : used here for margins and line spacing.                                           */
/* � string : the string to be drawn.                                                           */
/* Return                                                                                       */
/*static */ 



static STATUS DrawMultiTextFontTrueColor(TAG go_tag, USHORT x, USHORT y, USHORT height, USHORT width, const FONT_FORMAT_TRUECOLOUR *f_format,
                                    USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string)
{
    TAG area_tag = NULL;
    STATUS status = ERROR;
    if(OK == GuiGetGraphicObjectArea(go_tag, &area_tag))
    {
        status = APIDrawTextFontTrueColour( area_tag, (USHORT)(x+lm), (USHORT)(y+tm),  (USHORT)(width-lm-rm), (USHORT)(height-tm-bm), string, f_format);
    }    
    return status;
}


/* GuiDrawTextTrueColor                                                                                */
/* Uses multi-line text drawing                                                                 */
/* can be called from within the core eg fingerprinting and subtitles */

STATUS GuiDrawTextTrueColor(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const FONT_FORMAT_TRUECOLOUR *font_format)

{
      STATUS status = ERROR;
      if(area_tag != NULL)
      {
          status = DrawMultiTextFontTrueColor(area_tag, x, y, height, width, font_format, 0, 0, 0, 0, string);
      }
      return (status);
}


/* API Draw Text                                                                                */
/* Uses multi-line text drawing                                                                 */
/* can be called from within the core eg fingerprinting and subtitles */
STATUS GuiDrawText(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const TEXTFORMAT *format)
{
    STATUS status = OK;
    static CORE_FONT core_font;
    static FONT_FORMAT_TRUECOLOUR font_format;
    GRAPHIC_OBJECT *go;
    OSDYUVCOLOUR yuv;

    if(area_tag == NULL)
    {
        return ERROR;
    }
    core_font.font_type = TYPE_BM_FONT;
    core_font.font_ptr.bm_font = (BM_FONT *)format->font; /* FONT and BM_FONT are identical */

    /* map the old TEXTFORMAT to the new FONT_FORMAT */
    font_format.core_font = &core_font;
    font_format.point_size = 24; /* FIXME The point size should be sent by the core */
    font_format.font_style = FONT_STYLE_ANY;
    font_format.line_spacing = format->line_spacing;
    font_format.scaling_factor = (UBYTE)(format->text_size); /* 1:1 mapping of enum SF to #define'd SCALE_x_y */
    font_format.justification = (UBYTE)(format->justification); /* 1:1 mapping of enum JFY to #define'd JUSTIFICATION_x_y */

    go = GuiGetGraphicObject(area_tag);

    if(go != NULL && go->osdarea.palette!= NULL)
    { 
        yuv = go->osdarea.palette[format->colour_bg];
        font_format.bg_colour = daVinci3_AYUV2ARGB( yuv.transp << 24 | yuv.y << 16 | yuv.u << 8 | yuv.v);

        yuv = go->osdarea.palette[format->colour_fg];
        font_format.fg_colour = daVinci3_AYUV2ARGB( yuv.transp << 24 | yuv.y << 16 | yuv.u << 8 | yuv.v);

        yuv = go->osdarea.palette[format->emphasis_bg];
        font_format.emphasis_bg = daVinci3_AYUV2ARGB(yuv.transp << 24 | yuv.y << 16 | yuv.u << 8 | yuv.v);

        yuv = go->osdarea.palette[format->emphasis_fg];
        font_format.emphasis_fg = daVinci3_AYUV2ARGB( yuv.transp << 24 | yuv.y << 16 | yuv.u << 8 | yuv.v);
        status = DrawMultiTextFontTrueColor(area_tag, x, y, height, width, &font_format, 0, 0, 0, 0, string);
    }
    else
    {
        DBG((CVR_ERR, MOD_STT,"GuiDrawText: FAILED GraphicObject's palette is NULL\n"));
        status = ERROR;
    }
    return (status);
}

static STATUS GenerateBitmapCanvas(GRAPHIC_OBJ_TYPE go_type,GRAPHIC_OBJECT *go_area)
{
    STATUS rc = OK;
    BITMAP bitmap;
    OSDYUVCOLOUR *palette;
    USHORT numColours = go_area->properties.num_colours;
    UBYTE * paletteLookup = daVinciHEAP_allocate(numColours,DAVINCI_HEAP_USER_LEGACY);
    UBYTE *bitmapData = NULL;
    DavinciCanvas *canvas;

    DBG((CVR_FRQ, MOD_STT, "INFO: GenerateBitmapCanvas GoType:%#x GoArea:%#x\n",
                                                            go_type,
                                                            go_area ) );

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

/*****************************************************************************
 *
 *  Function Name : GuiResetCompositeGraphicObject
 *  Description   : This funtions reset the composite graphic object
 *
 *  Arguments In  : none
 *  Modifies      : none
 *  Returns       : OK
 *
 *****************************************************************************/
STATUS GuiResetCompositeGraphicObject(void)
{
     UBYTE i = 0;
     
     LGGraphicObject_SemPend();

     for(i=0; i<MAX_SUBTITLE_OBJECTS; i++)
     {
        /* It is the responsibility of CORE to remove the GraphicObject 0(using the call GuiRemoveGraphicObject(go_tag)). */
          subtitle_regions.go_tag[i] = NULL;
     }
     subtitle_regions.num_objects = 0;
     
     LGGraphicObject_SemRelease();
     return OK;
}

/*****************************************************************************
 *
 *  Function Name : GuiPopulateCompositeGraphicObject
 *  Description      : This funtions adds an object into the
 *                                 composite graphic object.
 *
 *  Arguments In  : area_tag  - tag of object to be added
                                     tag_ndex  - index inside composite object for this object
 *  Modifies      : none
 *  Returns       : OK or NOT_OK
 *
 *****************************************************************************/

STATUS GuiPopulateCompositeGraphicObject(TAG area_tag, USHORT tag_index)
{
     STATUS status = NOT_OK;
     GRAPHIC_OBJECT *gr_ob_tag = NULL;

    LGGraphicObject_SemPend();

    if(NULL != area_tag && tag_index < MAX_SUBTITLE_OBJECTS)
    {
      gr_ob_tag = GuiGetGraphicObject(area_tag);
      if(gr_ob_tag != NULL)
      {
          subtitle_regions.go_tag[tag_index] = gr_ob_tag->go_tag;
          subtitle_regions.num_objects++;
          status = OK;
      }

    }

    LGGraphicObject_SemRelease();
    return status;
}

/*****************************************************************************
 *
 *  Function Name : GuiDisplayCompositeGraphicObject
 *  Description   : This funtions posts the composite graphic object to Application
 *                  as a single graphics object  
 *  Arguments In  : none
 *  Modifies      : none
 *  Returns       : OK or NOT_OK
 *
 *****************************************************************************/
STATUS GuiDisplayCompositeGraphicObject(void)
{
    STATUS s = ERROR;
    LGGraphicObject_SemPend();
    s = DisplayCompositeGraphicObject();
    LGGraphicObject_SemRelease();
    return s;
}

static STATUS DisplayCompositeGraphicObject(void)
{
    STATUS retstate = OK;    /* return status */
    STATUS state=OK;
    GRAPHIC_OBJECT  *go_small;  /* points to the newly allocated graphic_object, if successful */
    OSDAREA osd_area;
    USHORT min_x = 0, min_y = 0, max_x = 0, max_y = 0;
    USHORT go_x = 0, go_y = 0, go_width = 0, go_height = 0;
    LGDavinciArea *da=NULL;
    UBYTE i=0;
    hDavinciCanvas canvas_big=NULL, canvas_small = NULL;
    DBG((CVR_FRQ, MOD_STT,"GuiDisplayCompositeGraphicObject: called\n"));

    if(subtitle_regions.num_objects > 0 && subtitle_regions.num_objects <= MAX_SUBTITLE_OBJECTS)
    {
        if(subtitle_regions.num_objects > 1)
        {
            /*Getting the  multiple graphic object data and calculating the rect */
            /*dimension for single big rect containing both the objects */
            go_small = GuiGetGraphicObject(subtitle_regions.go_tag[0]);

            if (go_small != NULL)
            {
                min_x=go_small->osdarea.x_start;
                min_y=go_small->osdarea.y_start;
                max_x= go_small->osdarea.x_start+ go_small->osdarea.width-1;
                max_y= go_small->osdarea.y_start+ go_small->osdarea.height-1;
            }
            
            for(i=1;i<subtitle_regions.num_objects;i++)
            {
                go_small = GuiGetGraphicObject(subtitle_regions.go_tag[i]);
                if(go_small != NULL) 
                {
                    go_x = go_small->osdarea.x_start;
                    go_y = go_small->osdarea.y_start;
                    go_width = go_small->osdarea.width;
                    go_height = go_small->osdarea.height;

                    min_x=MIN_GO(min_x, go_x);
                    min_y=MIN_GO(min_y, go_y);
                    max_x=MAX_GO(max_x, go_x+go_width-1);
                    max_y=MAX_GO(max_y, go_y+go_height-1);
                    DBG((CVR_FRQ, MOD_STT,"go_tag:%x ",go_small));
                }
                else
                {
                    DBG((CVR_ERR, MOD_STT,"\nERROR: GuiDisplayCompositeGraphicObject: GuiGetGraphicObject Failed::: go_tag = %x\n",subtitle_regions.go_tag[i]));
                }
                
            }

            osd_area.x_start = min_x;
            osd_area.y_start = min_y;
            osd_area.width = max_x-min_x+1;
            osd_area.height = max_y-min_y+1;
            
            /*Create the canvas for the big rectanngle calculated*/
            retstate= daVinci3_CreateCanvas(LGClientID, "DYNAMIC_MEMORY", 0, 0, osd_area.width , osd_area.height, &canvas_big);

            
            
            if(retstate != ERR_DAVINCI_OK)
            {
                DBG((CVR_ERR, MOD_STT,"GuiDisplayCompositeGraphicObject: daVinci3_CreateCanvas --FAILED  WxH:%dx%d \n",osd_area.width , osd_area.height ));
            }
            else
            {
               
                /* Blit multiple composite graphic object on to the single BIG Graphics Object */
                for(i=0;i<subtitle_regions.num_objects;i++)
                {
                    go_small = GuiGetGraphicObject(subtitle_regions.go_tag[i]);
                    
                    if(go_small != NULL)
                        canvas_small = LGGetCanvas(go_small->area_tag);
                    else
                        retstate = INVALID_TAG;
                        
                    if(0 == (canvas_big && canvas_small))
                    {
                       DBG((CVR_ERR, MOD_STT,"GuiDisplayCompositeGraphicObject:: ERROR - Canvas NULL canvas_big=%p, canvas_small = %p\n",canvas_big,canvas_small));
                       retstate = INVALID_TAG;
                    }
                    if(retstate == OK)
                    {
                        retstate = daVinci3_Blit(LGClientID, canvas_big,  go_small->osdarea.x_start-min_x, go_small->osdarea.y_start-min_y, go_small->osdarea.x_start-min_x+go_small->osdarea.width-1, go_small->osdarea.y_start-min_y+go_small->osdarea.height-1, 
                        canvas_small /* Source Canvas */, 0, 0, go_small->osdarea.width-1, go_small->osdarea.height-1, 0, BLITMODE_SRC_NO_TRANSLATE);
                        
                        if(retstate != ERR_DAVINCI_OK)
                        {
                           DBG((CVR_ERR, MOD_STT,"GuiDisplayCompositeGraphicObject: BLIT ERROR -- %d\n", retstate));
                        }
                    }
                   
                    /* Resize the first Graphic Object (ie., subtitle_regions.go_tag[0]) in the list of composite graphic objects */
                    if(i)
                    {
                       RemoveGraphicObject(subtitle_regions.go_tag[i]);
                    }
               }
               if(retstate == ERR_DAVINCI_OK)
               {
                   go_small = GuiGetGraphicObject(subtitle_regions.go_tag[0]);
                   if(go_small == NULL)
                   {
                       DBG((CVR_ERR, MOD_STT,"FATAL ERROR in GuiDisplayCompositeGraphicObject \n"));
                       return ERR_DAVINCI_FAILED;
                   }
                   
                   da = LGGetAreaPointer(go_small->area_tag);
                   if(da != NULL)
                   {
                        /*destroy this canvas and associate with a new canvas*/
                       state = daVinci3_DestroyCanvas(LGClientID, &da->canvas);
                   }
                   else
                   {
                       DBG((CVR_ERR, MOD_STT,"FATAL ERROR in GuiDisplayCompositeGraphicObject \nFIXME: free the GraphicObject that was acquired and stored the reference in go_small\n"));
                       /* FIXME: free the GraphicObject that was acquired and stored the reference in go_small */
                   }
                   
                   if(state != ERR_DAVINCI_OK)
                   {
                       DBG((CVR_ERR, MOD_STT,"GuiDisplayCompositeGraphicObject: daVinci3_DestroyCanvas failed\n"));
                   }

                   if(da!= NULL && go_small!= NULL)
                   {
                       da->canvas = canvas_big;
                       go_small->osdarea.x_start = da->x = min_x;
                       go_small->osdarea.y_start = da->y = min_y;
                       go_small->osdarea.width   = da->w = max_x - min_x +1;
                       go_small->osdarea.height  = da->h = max_y - min_y +1;
                   }
               }
            }
        }
        
        if (retstate == OK)
        {
           retstate = DisplayGraphicObject(subtitle_regions.go_tag[0]);
        }
    }
    else
    {
        retstate = ERROR;
        DBG((CVR_ERR, MOD_STT,"DisplayCompositeGraphicObject: FAILED - Too many composite subtitle objects : %d where as only %d are supported\n",subtitle_regions.num_objects, MAX_SUBTITLE_OBJECTS));
    }
    return retstate;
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
        if(go_semaphore == NULL)
        {
            DBG((CVR_ERR, MOD_STT,"FATAL: Semaphore creation failed in function LGGraphicObject_SemPend"));
            return ERR_DAVINCI_SYSTEM_ERROR;
        }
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

#ifdef GRAPHICS_FP_POLL_MODEL
/*  *********************************************************
    Semaphore operations to protect data shared by casm task and apptask. 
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
        fpData->pending = FALSE;
        fpData->goPayload.go_tag = 0;
        fpData->goPayload.go_type= 0;
        fpData->eventType = 0;
    }
    Fingerprint_SemRelease();
}
#endif  /* GRAPHICS_FP_POLL_MODEL */



