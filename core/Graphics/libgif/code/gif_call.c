/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Core
*  Task/Module Name     : GIF
*  File Name            : gif_call.c
*  Author               : LokeshB
*  Originated           : 
*
*  Description          : The GIF event handler functions
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:45:06  $
*
******************************************************************************/

#include <stdio.h> 
#include <string.h>

#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "hdiosd.h"
#include "hdistill.h"


#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apigfx.h" 
#include "coretask.h"
#include "gif_event.h"
#include "gif_agif.h"
#include "scrnman.h"
#include "cmi_cmm.h"
#include "davinciapi.h"
#include "davinciheap.h"
#include "apirtc.h"
#include "rtc.h"

#ifndef GIFTASK_USED
extern OS_EVENT *GFX_EV_QUEUE;
#define GIF_EV_QUEUE	GFX_EV_QUEUE
#define GIF_TASK		GFX_TASK
#endif

/* to count the ticks, 1tick = 20ms */
#define GIF_TIMER_DELAY (1)
#define TICK_TO_MS 40 /* Tick to milli sec */
extern TAG gif_data_partition_tag;
extern TAG first_gif_tag;
/* initially TRUE, such that even one GIF start will start counting the ticks */
static BOOLEAN activate_timer = TRUE;
/* maintained to count the ticks, 1 tick = 20ms */
static USHORT gif_tick = 0;
static ULONG timerId;
ULONG gifUserData = 0;
/************************************************************************/
typedef enum _state
{
	NOT_USED,
	USED
}STATE;

typedef struct _ani_gif_list
{
	TAG gif_tag;
	STATE state;
	struct _ani_gif_list *next;
}ANI_LIST;

ANI_LIST animated_list[MAX_ANIMATED_GIF];
ANI_LIST *first_ani_list = NULL;
/************************************************************************/

static void TryGifRelease(TAG gif_tag, STATUS status);
static STATUS DisplayGif(TAG gif_tag, ANIMATED_GIF *ani_gif_ptr, GIF_INFO *gif_info);
static void SetDisplayTime(ANIMATED_GIF *ani_gif_ptr);
static STATUS AddToAniList(TAG gif_tag);
static STATUS RemoveFromAniList(TAG gif_tag);

STATUS LGReadRow(TAG area_tag, USHORT area_x, USHORT area_y, UBYTE *read_buffer, USHORT num_pixels);
void gifTimerExpiryCallBack(ULONG timerId, TAG userData);

/*****************************************************************************
Function:		GifEventInitialise
Description:	Event handler function to initialise the Gif.
Parameters:		msg - message from the GIF/GFX task
Returns:		none
******************************************************************************/
void GifEventInitialise(OSMsg *msg)
{
	OS_PAYLOAD *payload;
	TAG gif_tag;
	ANIMATED_GIF *ani_gif_ptr;	
	STATUS retstate= OK;

	payload = msg->msg_pl;
	gif_tag = ((GFX_PL_DECODE_GIF *)payload->buffer)->gif_tag;
	ani_gif_ptr = (ANIMATED_GIF *)gif_tag;
	/* Set the timer only once */
	if(first_gif_tag == NULL)
	{
		activate_timer = TRUE;
	}
	retstate =  DecodeGif((GFX_PL_DECODE_GIF *)payload->buffer);	/* decoding into buffer is completed */
	if (retstate != OK)
	{
		TryGifRelease(gif_tag, retstate);
	}
}

/*****************************************************************************
Function:		GifEventStartorShow
Description:	Event handler function to handle start or show of the Gif.
Parameters:		msg - message from the GIF/GFX task
Returns:		none
******************************************************************************/
void GifEventStartorShow(OSMsg *msg)
{
	OS_PAYLOAD *payload;
	TAG gif_tag;
	ANIMATED_GIF *ani_gif_ptr;
	GIF_INFO *gif_info;
	STATUS status = OK;
	ANIMATION_OPTION animation_option;

	payload = msg->msg_pl;
	gif_tag = ((GFX_PL_DECODE_GIF *)payload->buffer)->gif_tag;
	animation_option = ((GFX_PL_DECODE_GIF *)payload->buffer)->animation_option;
	ani_gif_ptr = (ANIMATED_GIF *)gif_tag;
	gif_info = (GIF_INFO *)ani_gif_ptr->gif_info;

	if (ani_gif_ptr->ani_status != RUNNING && gif_info != NULL)
	{
		/* make the status as running */
		ani_gif_ptr->ani_status = RUNNING;
		
		/* requesting to change the area, or change display position */
		if (ani_gif_ptr->change_area == TRUE)
		{
            gif_info->hw_fg_area_tag = ani_gif_ptr->fg_area_tag;
			if(gif_info->hw_fg_area_tag == NULL)
			{
				TryGifRelease(gif_tag, INVALID_AREA_TAG);
			}
			else
			{
				USHORT top, height, width;
				/* restore the new values */
				gif_info->gif_x = ani_gif_ptr->gif_x;
				gif_info->gif_y = ani_gif_ptr->gif_y;
				gif_info->dest_width = ani_gif_ptr->dest_width;
				gif_info->dest_height = ani_gif_ptr->dest_height;
				/* extract from where ever last decode has been stopped */
				status = ExtractGif(ani_gif_ptr->fg_area_tag, ani_gif_ptr, ani_gif_ptr->gif_info, 0, 0);

				/* height and width to extract background contents of the GIF */
				if (ani_gif_ptr->scaling == TRUE)
				{
					height = gif_info->dest_height;
					width = gif_info->dest_width;
				}
				else
				{
					height = gif_info->log_screen_height;
					width = gif_info->log_screen_width;
				}
#if 1
                LGReadBlock(gif_info->hw_fg_area_tag, (USHORT)gif_info->gif_x, (USHORT)(gif_info->gif_y), width, height, ani_gif_ptr->backgroundBuffer, /* Unused argument */ 0);
#else
				/* should request for new background contents */
				for(top = 0; (top < height) && (ani_gif_ptr->ani_status == RUNNING); ++top)
				{
					LGReadRow (gif_info->hw_fg_area_tag, (USHORT)gif_info->gif_x, (USHORT)(gif_info->gif_y + top),
									(ani_gif_ptr->backgroundBuffer + (top * width)), (USHORT)width);
				}
#endif				
				ani_gif_ptr->change_area = FALSE;
			}
		}

		/* show first frame */
		if (animation_option == SHOW)
		{
			if (DisplayGif(gif_tag, ani_gif_ptr, gif_info) == OK)
			{
				ani_gif_ptr->ani_status = SHOWN;
				PostImageDecodeStatus(GIF_IMAGE, gif_tag, SHOWN);
			}
		}
		else if (animation_option == START)
		{
			AddToAniList((TAG)ani_gif_ptr);
			/* check whether the first frame already shown or not */
			/* if it is already shown no need to display */
			if (ani_gif_ptr->gif_background_status == TRUE)
			{
				status = DisplayGif(gif_tag, ani_gif_ptr, gif_info);
			}
			if (status == OK)
			{
				ani_gif_ptr->ani_status = RUNNING;
				SetDisplayTime(ani_gif_ptr);
				status = SetTimerForAnimation();
				PostImageDecodeStatus(GIF_IMAGE, gif_tag, STARTED);/* CALL BACK(GIF_STARTED) */
			}
			if (ani_gif_ptr->anim_infinite == FALSE)
			{
				ani_gif_ptr->to_stop_at_frame = ani_gif_ptr->num_frames;
			}
		}
	}
	else if (ani_gif_ptr->ani_status == RUNNING)
	{
		PostImageDecodeStatus(GIF_IMAGE, gif_tag, STARTED); /* it's already started */
	}
}

/*****************************************************************************
Function:		GifEventStoporHide
Description:	Event handler function to handle stop or hide of the Gif.
Parameters:		msg - message from the GIF/GFX task
Returns:		none
******************************************************************************/
void GifEventStoporHide(OSMsg *msg)
{
	OS_PAYLOAD *payload;
	TAG gif_tag;
	ANIMATED_GIF *ani_gif_ptr;
	GIF_INFO *gif_info;
	ANIMATION_OPTION animation_option;

	payload = msg->msg_pl;
	gif_tag = ((GFX_PL_DECODE_GIF *)payload->buffer)->gif_tag;
	animation_option = ((GFX_PL_DECODE_GIF *)payload->buffer)->animation_option;
	ani_gif_ptr = (ANIMATED_GIF *)gif_tag;				
	gif_info = (GIF_INFO *)ani_gif_ptr->gif_info;

	RemoveFromAniList(gif_tag);
	if (first_ani_list == NULL)
	{
		activate_timer = TRUE;
	}
	if (ani_gif_ptr->actual_background_tag != NULL)
	{
		if (animation_option == HIDE)
		{
			/* clear the GIF */
			ClearGif(ani_gif_ptr);
			ani_gif_ptr->ani_status = HIDDEN;
			PostImageDecodeStatus(GIF_IMAGE, gif_tag, HIDDEN);
		}
		else if (animation_option == STOP)
		{
			ani_gif_ptr->ani_status = STOPPED;
			PostImageDecodeStatus(GIF_IMAGE, gif_tag, STOPPED);
		}
	}
}

/*****************************************************************************
Function:		GifEventDestroy
Description:	Event handler function to destroy the Gif.
Parameters:		msg - message from the GIF/GFX task
Returns:		none
******************************************************************************/
void GifEventDestroy(OSMsg *msg)
{
	OS_PAYLOAD *payload;
	TAG gif_tag;
	ANIMATED_GIF *ani_gif_ptr;
	STATUS status = OK;
	USHORT index;

	payload = msg->msg_pl;
	gif_tag = ((GFX_PL_DECODE_GIF *)payload->buffer)->gif_tag;	
	ani_gif_ptr = (ANIMATED_GIF *)gif_tag;	

	if(ani_gif_ptr->state == DISCARDING)
	{
		/* if hide is not called externally */
		if (ani_gif_ptr->ani_status != HIDDEN)
		{
			ClearGif(ani_gif_ptr);
		}

		TryGifRelease(gif_tag, DESTROYED);
		memset(ani_gif_ptr, 0, sizeof(ANIMATED_GIF));

		/* all the GIF are destroyed, so stop the timer, stop counting the ticks */
		if(first_gif_tag == NULL)
		{
			extern ANIMATED_GIF animated_gif[];
			activate_timer = FALSE;
			/* to make sure that all available GIFS are deleted and no content exists */
			for (index = 0; index < MAX_ANIMATED_GIF; index++)
			{
				memset(&animated_gif[index], 0, sizeof(ANIMATED_GIF));
			}
		}

		if (msg->mailbox)
		{
			OSSyncResponse(&status, sizeof(status), msg->mailbox,
							GIF_TASK, 0, GIF_EV_RETURN, msg->mb_count);
		}
	}
}

/*****************************************************************************
Function:		GifEventNextFrameDecode
Description:	Event handler function to decode the next frame of the Gif.
Parameters:		msg - message from the GIF/GFX task
Returns:		none
******************************************************************************/
void GifEventNextFrameDecode(OSMsg *msg)
{
	OS_PAYLOAD *payload;
	ANIMATED_GIF *ani_gif_ptr;
	GIF_INFO *gif_info;
	STATUS status = ERROR;
	ANI_LIST *curr;

	payload = msg->msg_pl;
	curr = first_ani_list;
	/* start counting the ticks */
	gif_tick++;
	while(curr)
	{
		ani_gif_ptr = (ANIMATED_GIF *) curr->gif_tag;
		if( gif_tick == ani_gif_ptr->disp_time	&&
			ani_gif_ptr->ani_status == RUNNING )
		{
			/* decode the GIF */
			status = ExtractGif(ani_gif_ptr->fg_area_tag, ani_gif_ptr, ani_gif_ptr->gif_info, 0, 0);
			if (status != OK)
			{
				ClearGif(ani_gif_ptr);
				TryGifRelease((TAG)ani_gif_ptr, status);
			}
			else
			{
				gif_info = (GIF_INFO *)ani_gif_ptr->gif_info;
				/* to animate once */
				if(ani_gif_ptr->anim_infinite == FALSE && gif_info->num_frames == ani_gif_ptr->to_stop_at_frame)
				{
					ani_gif_ptr->ani_status = STOPPED;
					PostImageDecodeStatus(GIF_IMAGE, (TAG)ani_gif_ptr, STOPPED);
				}
				else
				{
					if (DisplayGif(ani_gif_ptr, ani_gif_ptr, gif_info) == OK)
					{
						SetDisplayTime(ani_gif_ptr);
					}
				}
			}
		}
		curr = curr->next;
	}

	/* if no gif exists or all the gif destroyed, don't start timer */
	if(first_ani_list != NULL)
	{
		activate_timer = TRUE;
		SetTimerForAnimation();
	}
}

/*****************************************************************************
Function:		TryGifRelease
Description:	Tries to release the allocated GIF memory.
Parameters:		gif_tag
				status - input, which posts the error message to calling function
Returns:		none
******************************************************************************/
static void TryGifRelease(TAG gif_tag, STATUS status)
{
	ANIMATED_GIF *ani_gif_ptr;

	ani_gif_ptr = (ANIMATED_GIF *)gif_tag;
	
	/* remove the gif_tag from the list of animated gif's */
	RemoveAnimatedGifMemory(gif_tag);
	/* remove from current animation list also */
	RemoveFromAniList(gif_tag);
	/* clear the buffer which has been allocated to decode */
	if (ani_gif_ptr->buffer_m_tag != NULL)	/* check if already not released */
	{
		if(daVinciHEAP_unlock( ani_gif_ptr->buffer_m_tag) == OK)
		    daVinciHEAP_releaseMoveableBlock( ani_gif_ptr->buffer_m_tag);
	}
	if (ani_gif_ptr->actual_background_tag != NULL)
	{
		if(daVinciHEAP_unlock( ani_gif_ptr->actual_background_tag) == OK)
		    daVinciHEAP_releaseMoveableBlock( ani_gif_ptr->actual_background_tag);
	}
	/* post status to application queue */
	PostImageDecodeStatus(GIF_IMAGE, gif_tag, status);
}

/*****************************************************************************
Function:		DisplayGif
Description:	Tries to display the GIF.
Parameters:		gif_tag - the gif tag.
				ani_gif_ptr - pointer to current gif.
				gif_info - pointer to current gif_info structure.
Returns:		OK
				ERROR
******************************************************************************/
static STATUS DisplayGif(TAG gif_tag, ANIMATED_GIF *ani_gif_ptr, GIF_INFO *gif_info)
{
	STATUS status = ERROR;
	if (ani_gif_ptr->scaling == TRUE)
	{
		status = DrawScaledGif(gif_tag, ani_gif_ptr->cur_image.draw_x, ani_gif_ptr->cur_image.draw_y, gif_info->dest_width, gif_info->dest_height);
	}
	else
	{
		status = Gif_Draw(gif_tag, ani_gif_ptr->cur_image.draw_x, ani_gif_ptr->cur_image.draw_y);
	}
	if (status != OK)
	{
		ClearGif(ani_gif_ptr);
		TryGifRelease(gif_tag, status);
	}
	return (status);
}

/*****************************************************************************
Function:		SetDisplayTime
Description:	Sets the display time for the given gif
Parameters:		ani_gif_ptr - pointer to current gif
Returns:		none
******************************************************************************/
static void SetDisplayTime(ANIMATED_GIF *ani_gif_ptr)
{
	if(ani_gif_ptr->time_to_next_frame >= 2)
	{
		/* should be divided by at least 2, since 1 tick = 20ms */
		ani_gif_ptr->disp_time = ani_gif_ptr->time_to_next_frame >> 1;
	}
	else
	{
		ani_gif_ptr->disp_time = ani_gif_ptr->time_to_next_frame;
	}
	/* this is the actual display time */
	ani_gif_ptr->disp_time += gif_tick;
}

/*****************************************************************************
Function:		SetTimerForAnimation
Description:	Sets the timer with event
Parameters:		none
Returns:		OK - if successful
				ERROR - if timer not set
******************************************************************************/
STATUS SetTimerForAnimation(void)
{
	STATUS status = ERROR;

	if (activate_timer == TRUE)
	{
#if 0 	
		status = TimerSetTimer(&timer_id, GIF_TIMER_DELAY, GIF_EV_QUEUE, GIF_TASK, GIF_TASK, GIF_NEXT_DECODING_FRAME);
#else
        /* When TimerSetTimer was called time needs to be provided in Ticks,
        APISetTimerCallback takes time in milli seconds , hence convert the 
        time in ticks to milliseconds 
        In Marquee 1 tick is equal to 40 milli sec , here also we will consider 
        1 tick = 40 milli sec
        Note: This part of code is not tested , since we do not have any active 
        projects with Animated GIF.
        Please test once Animated GIF is enabled*/
        APISetTimerCallback((GIF_TIMER_DELAY * TICK_TO_MS),
                           (TAG)&gifUserData,
                           gifTimerExpiryCallBack,
                           &timerId);
#endif
		activate_timer = FALSE;
	}
	return status;
}

void gifTimerExpiryCallBack(ULONG timerId, TAG userData)
{
    OS_STATUS osStatus = OS_NO_ERR;
    if((osStatus = OSQPostPayload(GIF_EV_QUEUE, GIF_NEXT_DECODING_FRAME, NULL, 0)) != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_LGC, "timerExpiryCallBack: GIF_NEXT_DECODING_FRAME posting failed OS_Status - %d\n",osStatus));
    }
    
}
/*****************************************************************************
Function:		AddToAniList
Description:	Adds to the list
Parameters:		none
Returns:		OK - if successful
				ERROR - if timer not set
******************************************************************************/
static STATUS AddToAniList(TAG gif_tag)
{
	USHORT i;
	USHORT status = ERROR;
	/* insert front operation */
	if (first_ani_list == NULL)
	{
		first_ani_list = &animated_list[0];
		first_ani_list->gif_tag = gif_tag;
		first_ani_list->state = USED;
		first_ani_list->next = NULL;
		status = OK;
	}
	else
	{
		for (i = 0; i < MAX_ANIMATED_GIF; i++)
		{
			if (animated_list[i].state == NOT_USED)
			{
				animated_list[i].gif_tag = gif_tag;
				animated_list[i].state = USED;
				animated_list[i].next = first_ani_list;
				first_ani_list = &animated_list[i];
				status = OK;
				break;
			}
		}
	}
	return status;
}

/*****************************************************************************
Function:		RemoveFromAniList
Description:	Removes from the list
Parameters:		none
Returns:		OK - if successful
				ERROR - if timer not set
******************************************************************************/
static STATUS RemoveFromAniList(TAG gif_tag)
{
	USHORT status = ERROR;
	ANI_LIST *curr, *prev;

	prev = curr = first_ani_list;
	if (NULL == first_ani_list)
	{
		return status;
	}
	/* if it is first node */
	if (first_ani_list->gif_tag == gif_tag)
	{
		first_ani_list = first_ani_list->next;
		curr->state = NOT_USED;
		status = OK;
	}
	else
	{
		while (curr->gif_tag != gif_tag && curr->next != NULL)
		{
			prev = curr;
			curr = curr->next;
		}
		if (curr->gif_tag == gif_tag)
		{
			prev->next = curr->next;
			curr->state = NOT_USED;
			status = OK;
		}
	}
	return status;
}





