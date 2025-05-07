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
*  File Name           : gif_agif.c
*  Author              : LokeshB
*  Originated          : 
*
*  Description         : The Gif module
*                      : to handle GIF image animation
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:45:06  $
*
******************************************************************************/

#include <stdio.h> 
#include "type.h" 
#include "apitype.h"

#ifdef GIFDECODE_USED
#include "ucos.h"
#include "hditype.h"
#include "apigui.h"
#include "apigfx.h"
#include "apirtc.h"
#include "hdiosd.h"
#include "rtc.h"
#include "coretask.h"
#include "gif_event.h"
#include "gif_agif.h"
#include "cmi_cmm.h"

TAG	first_gif_tag = NULL;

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
void AddAnimatedGifMemory(TAG gif_tag)
{
	ANIMATED_GIF* ani_gif_ptr;
		
	if ( first_gif_tag == NULL )
	{
		first_gif_tag = gif_tag;
		((ANIMATED_GIF*)gif_tag)->next_mem_tag = (ANIMATED_GIF*)0; 
		((ANIMATED_GIF*)gif_tag)->prev_mem_tag = (ANIMATED_GIF*)0; 
	}	
	else
	{
		ani_gif_ptr = first_gif_tag;
		
		while (ani_gif_ptr->next_mem_tag != NULL)
		{
			ani_gif_ptr = ani_gif_ptr->next_mem_tag;
		}
		
		ani_gif_ptr->next_mem_tag = (ANIMATED_GIF*)gif_tag;
		((ANIMATED_GIF*)gif_tag)->prev_mem_tag = ani_gif_ptr;
		((ANIMATED_GIF*)gif_tag)->next_mem_tag = (ANIMATED_GIF*)0; 	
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
 * Returns:       OK
 *				  ERROR
 *
 ***************************************************************************/
STATUS RemoveAnimatedGifMemory(TAG gif_tag)
{
	ANIMATED_GIF *ani_gif_ptr,
				 *gif_tag_to_delete;
	STATUS status = ERROR;
	
	gif_tag_to_delete =(ANIMATED_GIF *)gif_tag;
	ani_gif_ptr = (ANIMATED_GIF *)first_gif_tag;

	if(gif_tag_to_delete == ani_gif_ptr)
	{
		first_gif_tag = ani_gif_ptr->next_mem_tag;
		if(first_gif_tag != NULL)
		{
			((ANIMATED_GIF *)first_gif_tag)->prev_mem_tag = (void*)0;
		}
		status = OK;
	}
	else
	{
		while(ani_gif_ptr != gif_tag_to_delete && ani_gif_ptr != NULL)
		{
			ani_gif_ptr = ani_gif_ptr->next_mem_tag;
		}
		if(ani_gif_ptr == NULL)
		{
			status = ERROR;
		}
		else
		{
			((ANIMATED_GIF*)ani_gif_ptr->prev_mem_tag)->next_mem_tag = gif_tag_to_delete->next_mem_tag;
			if(gif_tag_to_delete->next_mem_tag != NULL)
			{
				((ANIMATED_GIF*)gif_tag_to_delete->next_mem_tag)->prev_mem_tag = ani_gif_ptr->prev_mem_tag;
			}
			status = OK;
		}
	}

	return status;
}


#endif /* GIFDECODE_USED */

