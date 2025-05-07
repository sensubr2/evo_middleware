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
*  Project Name        :  Core 2.5
*  Task/Module Name    :  GFX task - animated GIFs
*  File Name           :  gfx_agif.c
*  Author              :  Ben Ross
*  Originated          :  13/08/97
*
*  Description         : The Graphics Effects (GFX) task module
*                      : to handle GIF image animation
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   Couls  $$Date:   01 Mar 2002 13:06:08  $
*
******************************************************************************/ 

/* ANSI includes */
#include <stdio.h> 

/* General includes */
#include "type.h" 

/* API includes */
#include "apitype.h"

/* Intramodule includes */
#include "gfxcfg.h"

#ifdef GIFDECODE_USED
/* General includes */
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiosd.h"

/* API includes */
#include "apigui.h"
#include "apigfx.h"
#include "apirtc.h"

/* Intermodule includes */
#include "rtc.h"
#include "coretask.h"
#ifdef CMM_USED
#include "cmi_cmm.h"
#endif
/* Intramodule includes */
#include "gfx.h"
#include "gfxevent.h"
#include "gfx_agif.h"
#endif

#ifdef GIFDECODE_USED

static BOOLEAN timer_active = FALSE;
static USHORT  timer_delay = 0xffff;
static ULONG   timer_id;

#ifdef CMM_USED
static MEMORY_TAG first_mem_tag = NULL;
static MEMORY_TAG last_mem_tag = NULL;
#endif

static STATUS SetAnimationTimer(void);
static STATUS ClearAnimationTimer(void);

/*******************************************************************************
 *
 *  Function Name : AnimateSetGifStateEvent
 *  Description   : Handles change state message by calling AnmateSetGifState
 *  Parameters    : payload - message payload
 *  Changes       : 
 *  Returns       : Status
 *    
 ******************************************************************************/ 
STATUS AnimateSetGifStateEvent(GFX_PL_GIF_STATE *payload)
{ 
    STATUS status;
    status = AnimateSetGifState(payload->gif_tag, payload->state, payload->clear_area);
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : AnimateSetGifState
 *  Description   : Starts or stops animation of GIF image using gfx task
 *  Parameters    : ani_tag - tag of GIF image to alter
 *                  gif_state - new state to go into
 *  Changes       : 
 *  Returns       : OK or ERROR
 *    
 ******************************************************************************/ 
STATUS AnimateSetGifState(TAG ani_tag, ANIMATION_STATE animate_state, BOOLEAN clear_area)
{ 
    ANIMATED_GIF *ani_gif_ptr; /* Current animation information */
    ANIMATION_CONTROL *ani_con_ptr; /* Current animation information */
    STATUS status = ERROR;

#ifdef CMM_USED
    if (CMIMemoryLock( ani_tag, (void **)&ani_gif_ptr) != OK)
        return ERROR;
#else
    if (ani_tag == NULL)  return (ERROR);
    
    ani_gif_ptr = (ANIMATED_GIF *)ani_tag;
#endif
    
    if ((ani_gif_ptr->state != HIDDEN)       &&
        (ani_gif_ptr->state != DISPLAYED)    &&
        (ani_gif_ptr->state != DECODE_START) &&
        (ani_gif_ptr->state != DISCARDING)     )
    {
        return(ERROR);
    }
    
    if (animate_state == ERASE)
    {
        if (ani_gif_ptr->state != DECODE_START)
        {
            ani_gif_ptr->state = UNUSED;
        }
        
        if (clear_area == TRUE)
        {
            HDICopyOSDBlock(ani_gif_ptr->offscreen_area_tag, 
                ani_gif_ptr->fg_area_tag,  
                ani_gif_ptr->background_x, 
                0,
                ani_gif_ptr->log_screen_width, 
                ani_gif_ptr->log_screen_height,
                ani_gif_ptr->bitmap_x, 
                ani_gif_ptr->bitmap_y);
        }
        
        ani_con_ptr = (ani_gif_ptr->first_control ? ani_gif_ptr->first_control->next : NULL);
        if (ani_con_ptr == NULL)
        {
            return(ERROR);
        }
        ani_gif_ptr->first_control->next = NULL;
        PutControlBlockChainOnFreeList(ani_con_ptr);
        status = OK;
    }
    else if (animate_state == STOP_ANIMATION)
    {
        if ((ani_gif_ptr->state != DECODE_START)&&
            (ani_gif_ptr->state != DISCARDING)    )
        {
            ani_gif_ptr->state = HIDDEN;
            
            if (clear_area == TRUE)
            {
                HDICopyOSDBlock(ani_gif_ptr->offscreen_area_tag, 
                    ani_gif_ptr->fg_area_tag,  
                    ani_gif_ptr->background_x, 
                    0,
                    ani_gif_ptr->log_screen_width, 
                    ani_gif_ptr->log_screen_height,
                    ani_gif_ptr->bitmap_x, 
                    ani_gif_ptr->bitmap_y);
            }
            status = OK;
        }
    }
    else if (animate_state == START_ANIMATION)
    {
        if ((ani_gif_ptr->state == DISPLAYED) ||
            (ani_gif_ptr->state == HIDDEN)      )
        {
            ani_gif_ptr->state = DISPLAYED;
            ani_gif_ptr->current_control = ani_gif_ptr->first_control;
            ani_gif_ptr->time_to_next_frame = 0;
            AnimateCopyNextFrame(TRUE);  /* Imeadiately draw first frame, this sets timer too */
            status = OK;
        }
    }
    
#ifdef CMM_USED
    CMIMemoryUnlock( ani_tag );
    if (animate_state == ERASE)
    {
        RemoveAnimatedGifMemory( ani_tag );
    }
#endif
    
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : AnimateCopyNextFrame
 *  Description   : Copies next frame in GIF image animation
 *  Parameters    : None
 *  Changes       : 
 *  Returns       : OK
 *    
 ******************************************************************************/ 
STATUS AnimateCopyNextFrame(BOOLEAN starting_animation)
{
    ULONG time_left;
    ANIMATED_GIF *ani_gif_ptr;
    ANIMATION_CONTROL *plast;
    ANIMATION_CONTROL *pnew;
#ifdef CMM_USED
    MEMORY_TAG current;
    MEMORY_TAG next;
#else
    UBYTE loop;
#endif

    if ((timer_active == TRUE) && starting_animation == TRUE)
    {
        if (TimerRequestTimeLeft(GFX_TASK, timer_id, &time_left) != OK)
        {
            time_left = 0;
        }
    }
    else
    {
        time_left = 0;
    }
#ifdef CMM_USED
    current = first_mem_tag;
    
    while ( current != NULL )
    {
        if(CMIMemoryLock( current, (void **)&ani_gif_ptr ) != OK)
        {
			break;
        }
#else
    for (loop=0; loop < MAX_ANIMATED_GIF; loop++)
    {
        ani_gif_ptr = &(animated_gif[loop]);
#endif
        if (ani_gif_ptr->state == DISPLAYED)
        {
            plast = ani_gif_ptr->current_control;
            pnew  = ani_gif_ptr->current_control->next;

            
            if (!starting_animation)
            {
                if (ani_gif_ptr->time_to_next_frame < (USHORT)timer_delay) 
                    ani_gif_ptr->time_to_next_frame = 0;
                else
                    ani_gif_ptr->time_to_next_frame -= timer_delay;
            }
            else
            {
                if (ani_gif_ptr->time_to_next_frame != 0)
                {
                    ani_gif_ptr->time_to_next_frame -= (USHORT)(timer_delay - time_left);
                }
            }
            
            if (ani_gif_ptr->time_to_next_frame == 0)
            {
                /* Now get rid of the previous image if required */
                if ((plast->disposal_method == PREVIOUS)  ||
                    (plast->disposal_method == BACKGROUND)  )
                {
                    if ((plast->dest_x < pnew->dest_x)                                   ||
                        ((plast->dest_x + plast->width) > (pnew->dest_x + pnew->width))  ||
                        (plast->dest_y < pnew->dest_y)                                   ||
                        ((plast->dest_y + plast->height) > (pnew->dest_x + pnew->height))  )
                    {
                        HDICopyOSDBlock(ani_gif_ptr->offscreen_area_tag, 
                            ani_gif_ptr->fg_area_tag,
                            (USHORT)(ani_gif_ptr->background_x + plast->dest_x), 
                            plast->dest_y,
                            plast->width, 
                            plast->height,
                            (USHORT)(plast->dest_x + ani_gif_ptr->bitmap_x), 
                            (USHORT)(plast->dest_y + ani_gif_ptr->bitmap_y));
                    }
                }
                
                HDICopyOSDBlock(ani_gif_ptr->offscreen_area_tag, 
                    ani_gif_ptr->fg_area_tag,  
                    pnew->src_x, 
                    pnew->src_y,
                    pnew->width, 
                    pnew->height,
                    (USHORT)(pnew->dest_x + ani_gif_ptr->bitmap_x), 
                    (USHORT)(pnew->dest_y + ani_gif_ptr->bitmap_y));
                
                ani_gif_ptr->time_to_next_frame = pnew->frame_delay / 2;
                if (ani_gif_ptr->time_to_next_frame == 0)
                {
                    ani_gif_ptr->time_to_next_frame = 1;
                }
                
                ani_gif_ptr->current_control = ani_gif_ptr->current_control->next;
            }
        }
#ifdef CMM_USED
        next = ani_gif_ptr->next_mem_tag;
        CMIMemoryUnlock( current );
        current = next;
#endif
    }

    SetAnimationTimer();
    
    return (OK);
}

#ifdef CMM_USED
/****************************************************************************
 *
 * Function Name: AddAnimatedGifMemory
 *
 * Description:   Adds an animated GIF to the list of animated GIFs
 *
 * Parameters:    ani_gif_ptr - pointer to animated bitmap
 *
 * Returns:       Nothing
 *
 ***************************************************************************/
void AddAnimatedGifMemory( MEMORY_TAG mem_tag )
{
	ANIMATED_GIF *head_ani_gif, 
	ANIMATED_GIF *new_ani_gif;
	STATUS status = NOT_OK;

	status = CMIMemoryLock(mem_tag, (void **)&new_ani_gif);

	if (first_mem_tag != NULL 
		&& status == OK)
	{
		status = CMIMemoryLock(first_mem_tag, (void **)&head_ani_gif);
	}

	if (status == OK)
	{
		head_ani_gif->prev_mem_tag = mem_tag;
		
		CMIMemoryUnlock(first_mem_tag);
		new_ani_gif->next_mem_tag = first_mem_tag;
		new_ani_gif->prev_mem_tag = NULL;
		CMIMemoryUnlock(mem_tag);

		if (last_mem_tag == NULL)
		{
			last_mem_tag = mem_tag;
		}
		first_mem_tag = mem_tag;
	}
}

/****************************************************************************
 *
 * Function Name: RemoveAnimatedGifMemory
 *
 * Description:   Removes an animated GIF from the list of animated GIFs
 *
 * Parameters:    ani_gif_ptr - pointer to animated GIF
 *
 * Returns:       Nothing
 *
 ***************************************************************************/
void RemoveAnimatedGifMemory( MEMORY_TAG mem_tag )
{
    ANIMATED_GIF    *this_gif_ptr;
    ANIMATED_GIF    *next_gif_ptr;
    ANIMATED_GIF    *prev_gif_ptr;
    STATUS          status = OK;

    if(CMIMemoryLock(mem_tag, (void **)&this_gif_ptr) == OK)
    {
        if (this_gif_ptr->next_mem_tag != NULL)
        {
            status  = CMIMemoryLock(this_gif_ptr->next_mem_tag, (void **)&next_gif_ptr);
        }

        if (status  == OK && this_gif_ptr->prev_mem_tag != NULL)
        {
            status  = CMIMemoryLock(this_gif_ptr->prev_mem_tag, (void **)&prev_gif_ptr);
        }

        if (status == OK)
        {
           if (this_gif_ptr->next_mem_tag != NULL)
           {
              next_gif_ptr->prev_mem_tag = this_gif_ptr->prev_mem_tag;
           }
           else
           {
              last_mem_tag = this_gif_ptr->prev_mem_tag;
           }

           if (this_gif_ptr->prev_mem_tag != NULL)
           {
              prev_gif_ptr->next_mem_tag = this_gif_ptr->next_mem_tag;
           }
           else
           {
              first_mem_tag = this_gif_ptr->next_mem_tag;
           }

           CMIMemoryRelease(&mem_tag);
        }
        else
        {
			CORE_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "RemoveAnimatedGifMemory", "ERROR: Lock failed"));
        }

        CMIMemoryUnlock(this_gif_ptr->next_mem_tag);
        CMIMemoryUnlock(this_gif_ptr->prev_mem_tag);
    }
    else
    {
		CORE_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "RemoveAnimatedGifMemory", "ERROR: Lock failed"));
    }
}
#endif

/****************************************************************************
 *
 * Function Name: SetAnimationTimer
 *
 * Description:   Invoked when GIF animation requires a delay before next image
 *
 * Parameters: frame_delay - time to next frame in 100ths of second
 *
 * Returns: OK or ERROR
 *
 ***************************************************************************/
static STATUS SetAnimationTimer(void)
{
    STATUS status = OK;
    BOOLEAN timer_needed = FALSE;
    ANIMATED_GIF *ani_gif_ptr;
#ifdef CMM_USED
    MEMORY_TAG current;
    MEMORY_TAG next;
#else
    UBYTE loop;
#endif
    
    timer_delay = 0xffff;
#ifdef CMM_USED
    current = first_mem_tag;
    
    while ( current != NULL )
    {
        if(CMIMemoryLock( current, (void **)&ani_gif_ptr ) != OK)
        {
			break;
        }
#else
    for (loop=0; loop < MAX_ANIMATED_GIF; loop++)
    {
        ani_gif_ptr = &(animated_gif[loop]);
#endif
        if ((ani_gif_ptr->state == DISPLAYED)              &&
            (ani_gif_ptr->time_to_next_frame < timer_delay)  )
        {
            timer_delay = ani_gif_ptr->time_to_next_frame;
            timer_needed = TRUE;
        }
#ifdef CMM_USED
        next = ani_gif_ptr->next_mem_tag;
        CMIMemoryUnlock( current );
        current = next;
#endif
    }

    ClearAnimationTimer();
    
    if (timer_needed == TRUE)
    {
        status = TimerSetTimerEx(&timer_id,
            timer_delay,
            GFX_EV_QUEUE,
            GFX_TASK,
            GFX_TASK,
            GFX_EV_NEXT_GIF_FRAME);
        
        if(status == OK)
        {
            timer_active = TRUE; /* ie timer set */
        }
    }
        
    return status;                                         
}   

/****************************************************************************
 *
 * Function Name: ClearAnimationTimer
 *
 * Description:   Invoked to stop the animation timer
 *
 * Parameters: none
 *
 * Returns: OK or ERROR
 *
 ***************************************************************************/
static STATUS ClearAnimationTimer(void)
{
   if (timer_active)
   {
      (void)TimerClearTimerEx(GFX_TASK, timer_id);
      timer_active = FALSE;
   }

   return(OK);
}

#else /* GIFDECODE_USED */
#ifdef _ICC
/* St20 compiler can't cope with empty files */
static int x=0;
#endif /* _ICC */
#endif /* GIFDECODE_USED */

