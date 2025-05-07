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
*  Project Name        :  Core 3.1
*  Task/Module Name    :  GUI
*  File Name           :  Drawgo.c
*  Author              :  Ian Moore
*  Creation Date       :  13 August 2003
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
*  $Revision:   1.6  $$Author:   aravindan  $$Date:   Aug 25 2006 21:32:34  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apievent.h"
#include "apixdbg.h"

/* Intermodule includes*/
#include "coretask.h"
#include "cmi_cmm.h"
#include "coregui.h"
#include "coredbg.h"
#include "ca_core.h"

#define MAX_SUBTITLE_OBJECTS   (5)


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
    TAG               mem_tag;       /* Pointer to CMM tag for the palette + bitmap */
    BOOLEAN           sent;          /* Has the bitmap been sent to the EPG yet */
    BOOLEAN           mem_owned;     /* TRUE if CMM block owned by subtitle task */
} GRAPHIC_OBJECT;


typedef struct
{
    UBYTE num_objects;
    TAG go_tag[MAX_SUBTITLE_OBJECTS];
}COMPOSITE_GRAPHIC_OBJECT;

/* static variables */

static ULONG area_counter = 0;   /* used to generate a unique area_tag */
static GRAPHIC_OBJECT go_list[MAX_NUM_GRAPHIC_OBJECTS] = {0};
static COMPOSITE_GRAPHIC_OBJECT subtitle_regions = {0, {NULL, NULL, NULL, NULL, NULL}};

GRAPHIC_OBJECT *GuiGetGraphicObject(TAG go_tag);
STATUS GuiCheckGraphicObject(const OSDAREA *osdarea);
STATUS GuiAddGraphicObjectToList(const OSDAREA *new_info, TAG *go_tag, 
                          USHORT num_colours, GRAPHIC_OBJ_TYPE go_type);

/*****************************************************************************
 *
 *  Function Name : GuiClearGraphicObjectPool
 *  Description   : Clears the used subtitle graphic objects from the pool.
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

    for (count = 0; count < MAX_NUM_GRAPHIC_OBJECTS; count++)
    {
        area = &go_list[count];

        if ((area->go_tag != NULL) && (area->go_type == SUBTITLE))
        {
            /* Release memory associated with subtitle graphic objects
             * and notify application of removal */
            GuiRemoveGraphicObject(area->go_tag);

            area->go_tag = NULL;
        }
    }
    return OK;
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
    STATUS retstate;
    
    retstate = GuiCheckGraphicObject(osdarea);  /* Valid coords, no area clashes, etc. */
    if (retstate == OK)
    {
        retstate = GuiAddGraphicObjectToList(osdarea, go_tag, num_colours, go_type);
    }

    return retstate;
}

/*****************************************************************************
 *
 *  Function Name : GuiCheckGraphicObject
 *  Description   : Checks if the coords supplied for a proposed graphic object
 *                : are within bounds and do not clash with any existing area
 *
 *  Arguments In  : *osdarea  - pointer to the basic area parameters
 *  Modifies      : 
 *  Returns       : status    - OK if new area is to be allowed, else NOT_OK
 *    
 *****************************************************************************/
STATUS GuiCheckGraphicObject(const OSDAREA *osdarea)
{
    /* Dubious as to whether this is necessary - after all the EPG will */
    /* be taking control of the OSD area. Hence, not implemented - yet! */

    return OK;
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
    UBYTE *p_data = NULL;
    
    /* check for a free area */
    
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
        new_area->go_tag     = (TAG)area_counter; 
        new_area->go_type    = go_type;
        new_area->sent       = FALSE;
        new_area->mem_owned  = FALSE;
        new_area->mem_tag    = NULL;

        new_area->properties.bits_per_pixel = (go_type == FINGERPRINT) ? BPP1 : BPP8;
        new_area->properties.num_colours    = num_colours;
        new_area->properties.num_bitmaps    = 1; /* fixed at 1 bitmap for now */
        new_area->properties.period_ms        = 0; /* unused when 1 bitmap */

        /* attempt to reserve the memory for the palette + bitmap and get a tag */
        retstate = CMIMemoryRequest(&new_area->mem_tag, 
                                      NO_DISCARD,
                                      (size_t)((new_area->osdarea.height * new_area->osdarea.width)
                                      + (num_colours * sizeof(OSDYUVCOLOUR))));
        if (retstate != OK)
        {
            new_area->go_tag = NULL;  /* Release object slot if mem not available for bitmap */
            retstate = NOT_OK;
        }
        else
        {
            new_area->mem_owned = TRUE;
            
            /* Make a copy of the palette at the beginning of the mem region */
            if (CMIMemoryLock(new_area->mem_tag, (void **)&p_data) == OK)
            {
                memcpy(p_data, new_area->osdarea.palette, (num_colours * sizeof(OSDYUVCOLOUR)));
                CMIMemoryUnlock(new_area->mem_tag);
            }
            else
            {
                CMIMemoryRelease(&new_area->mem_tag);
                new_area->go_tag = NULL;
                retstate = NOT_OK;
            }
        }
        *go_tag = new_area->go_tag;        /* Tag value to be passed back up */
    }
    else
    {
        retstate = NOT_OK;
    }
    
    return (retstate);

 } 

/*****************************************************************************
 *
 *  Function Name : GuiClearGraphicObject
 *  Description   : Fills the bitmap of the specified graphic object with the 
 *                : background colour supplied.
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
    UBYTE *bitmap_data;         /* a pointer to the actual bitmap data */
        
    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
        if (CMIMemoryLock(area->mem_tag, (void **)&bitmap_data) == OK)
        {
            memset(bitmap_data + (area->properties.num_colours * sizeof(OSDYUVCOLOUR)),
                   bg_colour,
                   area->osdarea.height * area->osdarea.width);
            CMIMemoryUnlock(area->mem_tag);
            retstate = OK;
        }
        else
        {
            area->go_tag = NULL;
            CMIMemoryRelease(&area->mem_tag);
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
    STATUS retstate = NOT_OK;
    ULONG offset = 0;           /* holds an index to an offset in the output data buffer */
    USHORT i = 0;               /* counter */
    USHORT input_i;             /* indexes the appropriate byte in the input data buffer */
    UBYTE *outdata = NULL;      /* pointer to the output data buffer, i.e. the CMM region */
    UBYTE write_data;           /* temp var to hold result of output byte calculation */

    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
        /* get offset to location for start of data write */
        offset = (ULONG)area->properties.num_colours * sizeof(OSDYUVCOLOUR);   /* jump over palette */
        offset += (y * (ULONG)area->osdarea.width) + x;
        
        if (CMIMemoryLock(area->mem_tag, (void **)&outdata) == OK)
        {
            /* Note: the colour depth applies to the input data only */
            /* The output data is always 8BPP */
            switch (area->osdarea.c4_16)
            {
                case FOUR_COLOURS:
                    for (i = 0; (i < width) && (i < area->osdarea.width - x); i++)
                    {
                        input_i = i >> 2;         /* 0 0 0 0 1 1 1 1 2 2 2 2 etc */
                        /* Rightshift by 6,4,2 or 0 bits then mask with 00000011 */
                        write_data = (indata[input_i] >> (8 - ((i % 4) * 2))) & 0x03;
                        outdata[offset + i] = write_data;
                    }
                    break;
                case SIXTEEN_COLOURS:
                    for (i = 0; (i < width) && (i < area->osdarea.width - x); i++)
                    {
                        input_i = i >> 1;   /* 0 0 1 1 2 2 3 3 4 4 5 5 etc   */
                        /* Rightshift by 4 or 0 bits then mask with 00001111 */
                        write_data = (indata[input_i] >> (4 - ((i % 2) * 4))) & 0x0f;
                        outdata[offset + i] = write_data;
                    }
                    break;
                case TWO_FIVE_SIX_COLOURS:
                    memcpy(&outdata[offset],indata, width);
                    break;
                default:
                    break;
            }    
            CMIMemoryUnlock(area->mem_tag);
            retstate = OK;
        }
        else
        {
            area->go_tag = NULL;
            CMIMemoryRelease(&area->mem_tag);
        }
    }
    return retstate;
}

/*****************************************************************************
 *
 *  Function Name : GuiDrawGraphicObjectBlock
 *  Description   : Writes the data supplied to the output bitmap, performing
 *                : BPP mapping if required.
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *                : x         - x coord wrt graphic object left edge
 *                : y         - y coord wrt graphic object top edge
 *                : *bm       - a BITMAP struct containing the data
 *  Modifies      : 
 *  Returns       : status    - OK if area is valid, else NOT_OK
 *    
 *****************************************************************************/
STATUS GuiDrawGraphicObjectBlock(TAG go_tag, USHORT x, USHORT y, const BITMAP *bm)
{
    GRAPHIC_OBJECT *area = NULL;
    STATUS retstate = NOT_OK;
    ULONG init_offset = 0;    /* an offset into the CMM region to jump over the palette */
    ULONG line_offset = 0;    /* an offset into the CMM region to reference the current line */
    USHORT i;                 /* effectively the x coord of the current pixel */ 
    USHORT y_line;            /* the y coord of the line currently being rendered */
    USHORT input_i;           /* an index into the input data */
    UBYTE *outdata = NULL;    /* the CMM region */
    UBYTE write_data;         /* temp var to hold result of output byte calculation */

    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
        /* initialise offset to start of data region i.e. jump over palette */
        init_offset = (ULONG)area->properties.num_colours * sizeof(OSDYUVCOLOUR);
                
        if (CMIMemoryLock(area->mem_tag, (void **)&outdata) == OK)
        {
            /* Note: the colour depth applies to the input data only */
            /* The output data is always 8BPP */
            switch (area->osdarea.c4_16)
            {
                case FOUR_COLOURS:
                    for (y_line = y; y_line < (y + bm->height); y_line++)
                    {
                        line_offset = init_offset + ((ULONG)y_line * (ULONG)area->osdarea.width) + x;
                        for (i = 0; (i < bm->width) && (i < (area->osdarea.width - x)); i++)
                        {
                            input_i = i >> 2;         /* 0 0 0 0 1 1 1 1 2 2 2 2 etc */
                            input_i += ((y_line - y) * bm->width) >> 2; /* add line offset */
                            /* Rightshift by 6,4,2 or 0 bits then mask with 00000011 */
                            write_data = (bm->data[input_i] >> (8 - ((i % 4) * 2))) & 0x03;
                            outdata[line_offset + i] = write_data;
                        }
                    }
                    break;
                case SIXTEEN_COLOURS:
                    for (y_line = y; y_line < (y + bm->height); y_line++)
                    {
                        line_offset = init_offset + ((ULONG)y_line * (ULONG)area->osdarea.width) + x;
                        for (i = 0; (i < bm->width) && (i < area->osdarea.width - x); i++)
                        {
                            input_i = i >> 1;   /* 0 0 1 1 2 2 3 3 4 4 5 5 etc   */
                            input_i += ((y_line - y) * bm->width) >> 1; /* add line offset */
                            /* Rightshift by 4 or 0 bits then mask with 00001111 */
                            write_data = (bm->data[input_i] >> (4 - ((i % 2) * 4))) & 0x0f;
                            outdata[line_offset + i] = write_data;
                        }
                    }
                    break;
                case TWO_FIVE_SIX_COLOURS:
                    for (y_line = y; y_line < (y + bm->height); y_line++)
                    {
                        line_offset = init_offset + ((ULONG)y_line * (ULONG)area->osdarea.width) + x;
                        memcpy(&outdata[line_offset],&bm->data[(y_line - y) * bm->width], bm->width);
                    }
                    break;
                default:
                    break;
            }    
            CMIMemoryUnlock(area->mem_tag);
            retstate = OK;
        }
        else
        {
            area->go_tag = NULL;
            CMIMemoryRelease(&area->mem_tag);
        }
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
    GRAPHIC_OBJECT *area = NULL;   /* will hold the info for the current graphic_object */
    PL_GRAPHIC_OBJECT_DISPLAY payload;
    STATUS retstate = NOT_OK;    /* return status */
        
    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
        payload.go_tag  = area->go_tag;
        payload.go_type = area->go_type;
        
        if ((retstate = OSQEasyPost(&payload, sizeof(PL_GRAPHIC_OBJECT_DISPLAY), APP_EV_QUEUE, 
                        SUB_TASK, APP_TASK, EV_GRAPHIC_OBJECT_DISPLAY)) == OK)
        {
            area->sent = TRUE;
        }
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
    GRAPHIC_OBJECT *area = NULL;   /* will hold the info for the current graphic_object */
    PL_GRAPHIC_OBJECT_REMOVE payload;
    STATUS retstate = NOT_OK;    /* return status */
    
    /* if the area exists */
    if ((area = GuiGetGraphicObject(go_tag)) != NULL)
    {
        retstate = OK;
        /* and if it has been posted to the EPG */
        if (area->sent == TRUE)
        {
            payload.go_tag = area->go_tag;
            OSQEasyPost(&payload, sizeof(PL_GRAPHIC_OBJECT_REMOVE), APP_EV_QUEUE,
                SUB_TASK, APP_TASK, EV_GRAPHIC_OBJECT_REMOVE);

            /* if the EPG hasn't yet requested the CMM block, then release it */
            if (area->mem_owned == TRUE)
            {
                area->mem_owned = FALSE;
                CMIMemoryRelease(&area->mem_tag);
            }
        }
        else
        {
            area->mem_owned = FALSE;
            CMIMemoryRelease(&area->mem_tag);
        }
        
        area->go_tag = NULL;              /* free up graphic_object 'slot' */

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
    GRAPHIC_OBJECT *temp;
    BOOLEAN found = FALSE;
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
    GRAPHIC_OBJECT *area;
    STATUS retstate = NOT_OK;

    if ((area = GuiGetGraphicObject(go_tag)) != NULL)  /* if area_tag exists */
    {
        if (area->mem_owned == TRUE)
        {
            area->mem_owned = FALSE;
            
            go_data->x           = area->osdarea.x_start;
            go_data->y           = area->osdarea.y_start;
            go_data->height      = area->osdarea.height;
            go_data->width       = area->osdarea.width;
            go_data->datatag     = area->mem_tag;

            memcpy(&go_data->properties, &area->properties, sizeof(GRAPHIC_OBJ_PROPS));

            retstate = OK;
        }
    }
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
 *  Function Name : APIGetTagsFromCompositeGraphicObject
 *  Description   :      This function is used by application to get the 
 *                                    individual graphic object tags within
 *                                    a composite graphic object.
 *
 *  Arguments In  : comp_go_tag       - the graphic_object's 'index'
 *                                  num_objects        - number of objects
 *                                  tags_store             - pointer where tags would be stored 
 *  Modifies      : *tags_store
 *  Returns       : status         - OK or ERROR or PARAMETER_ERROR
 *    
 *****************************************************************************/
STATUS APIGetTagsFromCompositeGraphicObject(TAG comp_go_tag, 
                                                                                                    USHORT* num_objects, TAG* tags_store)
{
     STATUS status = PARAMETER_ERROR;
     UBYTE i;
     if(num_objects != NULL && tags_store != NULL)
     {
          if(comp_go_tag == &subtitle_regions)
          {
               for(i=0; i< *num_objects; i++)
               {
                    *(tags_store + i) = subtitle_regions.go_tag[i];
               }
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
      GuiAddGraphicObjectToList(&osdarea, object, 2, FINGERPRINT);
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
 *  Function Name : GuiGetGraphicObjectMemory
 *  Description   : Retrieve the memory tag of a graphic_object given the area_tag 
 *
 *  Arguments In  : go_tag    - the graphic_object's 'index'
 *  Modifies      : 
 *  Returns       : a pointer to the memory tag.
 *    
 *****************************************************************************/

void * GuiGetGraphicObjectMemory(TAG go_tag)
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


/*****************************************************************************
 *
 *  Function Name : GuiResetCompositeGraphicObject
 *  Description      : This funtions clears the composite graphic object
 *
 *  Arguments In  : none
 *  Modifies      : none
 *  Returns       : OK
 *    
 *****************************************************************************/
STATUS GuiResetCompositeGraphicObject(void)
{
     UBYTE i;

     for(i=0; i<MAX_SUBTITLE_OBJECTS; i++)
     {
          subtitle_regions.go_tag[i] = NULL;
     }
     subtitle_regions.num_objects = 0;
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

     if(NULL != area_tag && tag_index < MAX_SUBTITLE_OBJECTS)
     {
          gr_ob_tag = GuiGetGraphicObject(area_tag);
          if(gr_ob_tag != NULL)
          {
               gr_ob_tag->sent = TRUE;
               subtitle_regions.go_tag[tag_index] = gr_ob_tag->go_tag;
               subtitle_regions.num_objects++;
          status = OK;
          }
          
     }     
     return status;
}

/*****************************************************************************
 *
 *  Function Name : GuiDisplayCompositeGraphicObject
 *  Description      : This funtions posts the composite graphic object to Application
 *
 *  Arguments In  : none
 *  Modifies      : none
 *  Returns       : OK or NOT_OK
 *    
 *****************************************************************************/
STATUS GuiDisplayCompositeGraphicObject(void)
{
     PL_GRAPHIC_OBJECT_DISPLAY payload;
     STATUS retstate = NOT_OK;    /* return status */
     if(subtitle_regions.num_objects !=0)        
     {
          payload.go_tag  = &subtitle_regions;
          payload.go_type = COMPOSITE_GRAPHIC_OBJECT_TYPE;
        
          retstate = OSQEasyPost(&payload, sizeof(PL_GRAPHIC_OBJECT_DISPLAY), APP_EV_QUEUE, 
                        SUB_TASK, APP_TASK, EV_GRAPHIC_OBJECT_DISPLAY);
     }
     return retstate;
}

/*****************************************************************************
 *
 *  Function Name : GuiClearGraphicObjectTrueColor
 *
 *  Description   : This functionality is not available in DV2 currently.
 *                  Just return OK to the caller.
 *
 *  Arguments In  : go_tag
 *                  colourInARGB
 *  Modifies      : 
 *  Returns       : OK 
 *    
 *****************************************************************************/
STATUS GuiClearGraphicObjectTrueColor(TAG go_tag, ULONG colourInARGB)
{
    return ( OK );
}


