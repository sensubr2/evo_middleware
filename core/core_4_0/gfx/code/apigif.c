/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : GIF
*  File Name           : apigif.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : API's exposed to application.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:42:24  $
*
******************************************************************************/

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"
#ifdef GIFDECODE_USED
#include "ucos.h"
#include "hditype.h"
#include "coretask.h"
#include "cmi_cmm.h"
#include "api_cmm.h"

#include "gif_event.h"
#include "gif_agif.h"
#include "scrnman.h"

extern TAG gif_data_partition_tag;
ANIMATED_GIF animated_gif[MAX_ANIMATED_GIF];

#ifndef GIFTASK_USED
extern OS_EVENT *GFX_EV_QUEUE;
#define GIF_EV_QUEUE	GFX_EV_QUEUE
#define GIF_TASK		GFX_TASK
#endif /*GIFTASK_USED*/

/*****************************************************************************
Function:		APIGifInitialize
Description:	Initializes the structure with the parameters specified
Parameters:		gif_data	- Input
				gif_tag		- Output
Returns:		OK
				ERROR	- No slot available
******************************************************************************/
STATUS APIGifInitialize(const UBYTE *gif_data, TAG *gif_tag)
{
	STATUS status = ERROR;
	USHORT loop;

	if(gif_data != NULL)
	{
		for ( loop = 0; loop < MAX_ANIMATED_GIF; loop++ )
		{
			if (animated_gif[loop].state == UNUSED)
			{
				*gif_tag = &animated_gif[loop];
				animated_gif[loop].state = DECODE_START;
				animated_gif[loop].gif_data = gif_data;
				status = OK;
				break;
			}
		}
		if(status == ERROR)
		{
			*gif_tag = NULL;
			status = (ERROR_MAX_TAGS);
		}
	}
	return (status);
}

/*****************************************************************************
Function:      APIGifSetDisplayParameters

Description:   Post message to the GFX task containing a payload with the data
               required to draw an animated gif

Parameters:    area		- The OSD area to be drawn to
               x,y      - Co-ordinates of image.
               dw, dh	- destination width and height (if not specified no scaling)
               gif_tag  - input, existing gif_tag should be used

Returns:       OK
               ERROR

*****************************************************************************/
STATUS APIGifSetDisplayParameters(TAG area, TAG gif_tag, USHORT x, USHORT y, USHORT dw, USHORT dh)
{
	STATUS status = ERROR;
	GFX_PL_DECODE_GIF payload;
	ANIMATED_GIF *ani_gif_ptr = NULL;

	ani_gif_ptr = (ANIMATED_GIF *)gif_tag;

	if (ani_gif_ptr != NULL)
    {
		/* check if the function called without having been initialized */
		if (ani_gif_ptr->gif_data == NULL)
		{
			return (ERROR);
		}

		ani_gif_ptr->state = DECODE_START;
		
		/* set the scaling option */
		if (dw == 0 || dh == 0)
		{
			ani_gif_ptr->scaling = FALSE;
			payload.dest_width = ani_gif_ptr->dest_width = dw;
			payload.dest_height = ani_gif_ptr->dest_height = dh;
		}
		else
		{
			payload.dest_width = ani_gif_ptr->dest_width = dw;
			payload.dest_height = ani_gif_ptr->dest_height = dh;
			ani_gif_ptr->scaling = TRUE;
		}
		
		payload.fg_area	  = area;
		payload.x         = ani_gif_ptr->gif_x = x;
		payload.y         = ani_gif_ptr->gif_y = y;
		payload.gif_data  = ani_gif_ptr->gif_data;
		payload.gif_tag   = gif_tag;
		/* Advanced GIF options not required - add new API call to set these? */
		payload.ago.load_palette               = FALSE;
		payload.ago.keep_colour_mask           = 0;
		payload.ago.defer_animation_start      = FALSE;
		payload.ago.use_gif_background_colour  = FALSE;
		ani_gif_ptr->ani_status = INITIALISED;

		if (ani_gif_ptr->fg_area_tag == NULL)
		{
			ani_gif_ptr->fg_area_tag = area;
			status = GFXSendMessage(GIF_INITIALIZE_EVENT, &payload, sizeof(payload), GIF_EV_QUEUE);
		}
		else
		{
			ani_gif_ptr->fg_area_tag = area;
			ani_gif_ptr->change_area = TRUE;
			ClearGif(ani_gif_ptr);
			status = GFXSendMessage(GIF_START_EVENT, &payload, sizeof(payload), GIF_EV_QUEUE);
		}

        if (status != OK)
        {
            ani_gif_ptr->state = UNUSED;
        }
	}	

	return status;
}

/*****************************************************************************
Function:      APIGifshow

Description:   Always shows only first frame

Parameters:    gif_tag  - gif tag of the gif to be started.

Returns:       OK
			   ERROR

*****************************************************************************/
STATUS APIGifShow(TAG gif_tag)
{
	STATUS status = ERROR;
	GFX_PL_DECODE_GIF payload;
	ANIMATED_GIF *ani_gif_ptr;

	ani_gif_ptr = (ANIMATED_GIF *) gif_tag;
	if(ani_gif_ptr != NULL)
	{
		payload.gif_tag = gif_tag;
		payload.fg_area = ani_gif_ptr->fg_area_tag;
		payload.x = ani_gif_ptr->gif_x;
		payload.y = ani_gif_ptr->gif_y;
		payload.dest_width = ani_gif_ptr->dest_width;
		payload.dest_height = ani_gif_ptr->dest_height;
		payload.gif_data = ani_gif_ptr->gif_data;
		payload.animation_option = SHOW;
		if(ani_gif_ptr->ani_status != SHOWN && ani_gif_ptr->state != UNUSED)
		{
			/* if num_frames = 0, no need to restart */
			if (ani_gif_ptr->actual_background_tag != NULL &&
				ani_gif_ptr->num_frames > 0)
			{
				ClearGif(ani_gif_ptr);
				ani_gif_ptr->ani_status = INITIALISED;
				status = GFXSendMessage(GIF_INITIALIZE_EVENT, &payload, sizeof(payload), GIF_EV_QUEUE);
				if (OK == status)
				{
					status = GFXSendMessage(GIF_START_EVENT, &payload, sizeof(payload), GIF_EV_QUEUE);
				}
			}
			else	/* if it is first time */
			{
				/* very important to update the status */
				ani_gif_ptr->ani_status = INITIALISED;
				status = GFXSendMessage(GIF_START_EVENT, &payload, sizeof(payload), GIF_EV_QUEUE);
			}
		}
		else if(ani_gif_ptr->ani_status == SHOWN)
		{
			return (REPEATED_OPERATION);
		}
		else if (ani_gif_ptr->state == UNUSED)
		{
			status = OK;
		}
	}
	return status;
}


/*****************************************************************************
Function:      APIGifhide

Description:   Hides the gif, i.e., clears the gif from the screen

Parameters:    gif_tag  - gif tag of the gif to be started.

Returns:       OK
			   ERROR

*****************************************************************************/
STATUS APIGifHide(TAG gif_tag)
{
	STATUS status = ERROR;
	ANIMATED_GIF *ani_gif_ptr;
	GFX_PL_DECODE_GIF payload;

	ani_gif_ptr = (ANIMATED_GIF *)gif_tag;

	if(ani_gif_ptr != NULL)
	{
		payload.gif_tag = gif_tag;
		payload.animation_option = HIDE;
		if(ani_gif_ptr->ani_status != HIDDEN && ani_gif_ptr->state != UNUSED)
		{
			if (ani_gif_ptr->actual_background_tag != NULL)
			{
				ani_gif_ptr->ani_status = HIDDEN;
				ClearGif(ani_gif_ptr);	/* Synchronous job */
				status = OK;
				/* post the message to application */
				PostImageDecodeStatus(GIF_IMAGE, gif_tag, HIDDEN);
			}
			else
			{
				status = GFXSendMessage(GIF_STOP_EVENT, &payload, sizeof(payload), GIF_EV_QUEUE);
			}
		}
		else if(ani_gif_ptr->ani_status == HIDDEN)
		{
			return (REPEATED_OPERATION);
		}
		else if(ani_gif_ptr->state == UNUSED)
		{
			status = OK;
		}
	}
	return status;
}


/*****************************************************************************
Function:      APIGifStart

Description:   To start animating the GIF.

Parameters:    gif_tag  - gif tag of the gif to be started.

Returns:       OK
			   ERROR

*****************************************************************************/
STATUS APIGifStart(TAG gif_tag, BOOLEAN anim_infinite)
{
	STATUS status = ERROR;
	GFX_PL_DECODE_GIF payload;
	ANIMATED_GIF *ani_gif_ptr;

	ani_gif_ptr = (ANIMATED_GIF *) gif_tag;

	if(ani_gif_ptr != NULL)
	{
		ani_gif_ptr->anim_infinite = anim_infinite;
		payload.gif_tag = gif_tag;
		payload.animation_option = START;

		if (ani_gif_ptr->ani_status == HIDDEN)
		{
			return (INVALID_OPERATION_SEQUENCE);
		}
		
		if (ani_gif_ptr->ani_status != RUNNING && ani_gif_ptr->state != UNUSED)
		{
			status = GFXSendMessage(GIF_START_EVENT, &payload, sizeof(payload), GIF_EV_QUEUE);
		}
		else if(ani_gif_ptr->ani_status == RUNNING)
		{
			return (REPEATED_OPERATION);
		}
		else if(ani_gif_ptr->state == UNUSED)
		{
			status = OK;
		}
		
	}
	return status;
}

/*****************************************************************************
Function:      APIGifStop

Description:   To stop the GIF animation.

Parameters:    gif_tag  - gif tag of the gif to be stopped

Returns:       OK
			   ERROR

*****************************************************************************/
STATUS APIGifStop(TAG gif_tag)
{
	STATUS status = ERROR;
	GFX_PL_DECODE_GIF payload;
	ANIMATED_GIF *ani_gif_ptr;

	ani_gif_ptr = (ANIMATED_GIF *) gif_tag;
	if(ani_gif_ptr != NULL)
	{
		payload.gif_tag = gif_tag;
		payload.animation_option = STOP;

		if (ani_gif_ptr->ani_status == HIDDEN || ani_gif_ptr->ani_status == SHOWN)
		{
			return (INVALID_OPERATION_SEQUENCE);
		}
		
		if (ani_gif_ptr->ani_status != STOPPED && ani_gif_ptr->state != UNUSED)
		{
			status = GFXSendMessage(GIF_STOP_EVENT, &payload, sizeof(payload), GIF_EV_QUEUE);
		}
		else if(ani_gif_ptr->ani_status == STOPPED)
		{
			return (REPEATED_OPERATION);
		}
		else if(ani_gif_ptr->state == UNUSED)
		{
			status = OK;
		}
		
	}
	return status;
}

/*****************************************************************************
Function:      APIGifDestroy

Description:   This function sends the message to destroy the gif memory contents

Parameters:    gif_tag  - gif tag of the gif to be Destroyed.

Returns:       OK
			   ERROR

*****************************************************************************/
STATUS APIGifDestroy(TAG gif_tag)
{
	STATUS status = ERROR;
	GFX_PL_DECODE_GIF payload;
	ANIMATED_GIF *ani_gif_ptr;
	ULONG ret_ev;

	ani_gif_ptr = (ANIMATED_GIF *) gif_tag;
	if(ani_gif_ptr != NULL)
	{
		payload.gif_tag = gif_tag;
		if (ani_gif_ptr->state != UNUSED)
		{
			ani_gif_ptr->state = DISCARDING;
			/* made synchronous */
			if(OSQEasyPostSync(&payload, sizeof(payload), GIF_EV_QUEUE, GIF_TASK,
				GIF_TASK, GIF_DESTROY_EVENT, &ret_ev, &status, sizeof(status)) != OK)
			{
				status = ERROR;
			}
		}
		else if(ani_gif_ptr->state == UNUSED)
		{
			status = OK;
		}
	}
	return status;	/* status returned from task - synchronously */
}

/*****************************************************************************
Function:      APIGifDecodeIntoBuffer

Description:   Gets the decoded image into buffer.
Parameters:    gif_tag
Returns:       OK
			   ERROR
 *****************************************************************************/
STATUS APIGifDecodeIntoBuffer(UBYTE *imageBuffer, OSDYUVCOLOUR *palette, const UBYTE *gif_data)
{
	STATUS status = OK;
	USHORT loop;
	GIF_INFO gif_info = {0};
	ANIMATED_GIF ani_gif_ptr = {0};

	if(gif_data != NULL && imageBuffer != NULL)
	{
		for (loop = 0; loop < 256; loop++)
		{
			gif_info.gif_global_color_map[loop] = (UBYTE)loop;
		}
		gif_info.file.first_byte = gif_data;
		gif_info.file.file_position = 0;
		gif_info.area_bpp = BPP8;	/* assumed 256 color, can't extract as no area tag specified */
		gif_info.ani_gif_ptr = &ani_gif_ptr;
		status = ExtractGif(0, 0, &gif_info, imageBuffer, palette);
		ani_gif_ptr.gif_info = &gif_info;
	}
	return status;
}

/*****************************************************************************
Function:      APIGifGetAnimationStatus

Description:   Gets the status of the animation.
Parameters:    gif_tag
Returns:       OK
			   ERROR
 *****************************************************************************/
STATUS APIGifGetAnimationStatus(TAG gif_tag, USHORT *ani_status, USHORT *frame_number)
{
	STATUS status = ERROR;
	ANIMATED_GIF *ani_gif_ptr;
	ani_gif_ptr = (ANIMATED_GIF *)gif_tag;

	if (ani_gif_ptr != NULL) /* if gif_tag provided is invalid */
	{
		if (ani_gif_ptr->gif_info == NULL)
		{
			*frame_number = 0;
		}
		else
		{
			*frame_number = ((GIF_INFO *)(ani_gif_ptr->gif_info))->num_frames;
		}
		if (ani_gif_ptr->ani_status == RUNNING)
		{
			*ani_status = STARTED;
		}
		else
		{
			*ani_status = (USHORT)ani_gif_ptr->ani_status;
		}
		status = OK;
	}
	return status;
}


/*****************************************************************************
Function:      APIGetGifSize

Description:   Gets the size of the GIF (logical screen size)
Parameters:    width, height
Returns:       OK 
               ERROR - Problem processing GIF 
 *****************************************************************************/

STATUS APIGetGifSize(const UBYTE *gif_data, USHORT *width, USHORT *height)
{
	STATUS status = ERROR;

	if(gif_data != NULL)
	{
		status = GetGifSize(gif_data, width, height);
	}
	return (status);
}

#else /* not GIFDECODE_USED */

STATUS APIGetGifSize(const UBYTE *gif_data, USHORT *width, USHORT *height)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifDecodeIntoBuffer(/*TAG area, */UBYTE *imageBuffer, OSDYUVCOLOUR *palette, const UBYTE *gif_data)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifInitialize(const UBYTE *gif_data, TAG *gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifDestroy(TAG gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifGetAnimationStatus(TAG gif_tag, USHORT *ani_status, USHORT *frame_number)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifHide(TAG gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifSetDisplayParameters(TAG area, TAG gif_tag, USHORT x, USHORT y, USHORT dw, USHORT dh)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifShow(TAG gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifStart(TAG gif_tag, BOOLEAN anim_infinite)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifStop(TAG gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIIsAnimatedGif(const UBYTE *gif_data, BOOLEAN *isAnimated)
{
	return (ILLEGAL_FEATURE);
}

#endif /* GIFDECODE_USED */

