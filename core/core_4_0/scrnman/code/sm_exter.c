/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : 
*  Task/Module Name    :
*  File Name           : sm_exter.c
*  Author              : A.J. Goodwin
*  Originated          :
*
*  Description         : Screen Manager external routines
*                        available to other core tasks
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*               Issue             Author           Date        Time
*  $Revision:   1.7  $$Author:   prakashk  $$Date:   Nov 03 2006 14:40:24  $
*
******************************************************************************/
                                 
    
/* include files */

#include <stdio.h>

#include "type.h"
#include "apitype.h"
#include "ucos.h" 
#include "apiscrmn.h"
#include "sm_priv.h"
#include "scrnman.h"
#include "coretask.h"

/* constants */

/* static variables */
                              
/* SCREEN MANAGER EXTERNAL ROUTINES */  

/*******************************************************************************
 *
 *  Function Name :  GetAreaHardwareTag
 *  Description   :  Given an area tag this routine returns the hardware
 *                   tag (the tag to be passed to HDI routines)
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - area tag does not exist
 *                      FAIL              - failure
 *    
 ******************************************************************************/

                                         
 STATUS GetAreaHardwareTag(TAG area, TAG *hw_tag)
 { 
    STATUS retstate = OK; /* return value of function */ 
    
    SMWaitOnSemaphore(); 

    if (hw_tag != NULL) 
    {
    
        if (SMDoesAreaTagExist(area) == FALSE)
        {
            /* illegal area tag */
        
            retstate = ILLEGAL_AREA_TAG;
        }
        else
        {
            SMGetAreaInfo(area, AI_HDI_TAG, hw_tag);
        } 

    }
    else
    {
        retstate = FAIL;
    } 
                        
    SMReleaseSemaphore();
    
    return (retstate);
 }
   
/*******************************************************************************
 *
 *  Function Name :  GetAreaSize
 *  Description   :  Given an area tag this routine gets the size of the
 *                   area.
 *  Parameters    :  area_tag - area from which to retrieve the size
 *                   width    - width of area
 *                   height   - height of area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - area tag does not exist 
 *    
 ******************************************************************************/

              

STATUS GetAreaSize(TAG area_tag, USHORT *width, USHORT *height)
{
    STATUS retstate = OK; /* return value of the function */ 
    
    SMWaitOnSemaphore();

    if ((width != NULL) && (height != NULL))
    {
    
        if (SMDoesAreaTagExist(area_tag) == FALSE)
        {
            /* illegal area tag */
        
           retstate = ILLEGAL_AREA_TAG;
        }
        else
        {   
            /* obtain information from area_tag parameter */

            SMGetAreaInfo(area_tag, AI_WIDTH, width);
            SMGetAreaInfo(area_tag, AI_HEIGHT, height);
        }
    }
    else
    {
        retstate = FAIL;
    }
                        
    SMReleaseSemaphore();
    
    return (retstate);
}

/*******************************************************************************
 *
 *  Function Name :  GetAreaBitsPerPixel
 *  Description   :  Given an area tag this routine determines the number of
 *                   bits per pixel for the area (2 or 4).
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - area tag does not exist 
 *                      FAIL              - failure
 *    
 ******************************************************************************/

              

STATUS GetAreaBitsPerPixel(TAG area_tag, BPP *bits_per_pixel)
{                                                              
    STATUS retstate = OK;            /* return value of the function */ 
    COLOUR_DEPTH coldepth;      /* colour depth of area 4 or 16 */ 
    
    SMWaitOnSemaphore();
    
    if (bits_per_pixel != NULL)
    {

        if (SMDoesAreaTagExist(area_tag) == FALSE)
        {
            retstate = ILLEGAL_AREA_TAG;
        }
        else
        {
            /* legal area tag */
          
            SMGetAreaInfo(area_tag, AI_COLDEPTH, &coldepth);    
        
            switch (coldepth)
            {
                case FOUR_COLOURS:
                    *bits_per_pixel = BPP2;
                    break;
               
                case SIXTEEN_COLOURS:
                    *bits_per_pixel = BPP4;
                    break;
               
#ifndef HDI2
                case TWO_FIVE_SIX_COLOURS:
                    *bits_per_pixel = BPP8;
                    break;
#endif /* ifndef HDI2 */
                default:
                    retstate = FAIL;
                    break;
            }      
        }
    }
    else
    {
        retstate = FAIL;
    } 
    
 
    SMReleaseSemaphore();
    
    return (retstate);
} 

/*******************************************************************************
 *
 *  Function Name :  FreeOSDArea
 *  Description   :  Given an area tag this routine deletes the area from the display
 *  Parameters    :  area_tag - tag of area to be deleted
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - area tag does not exist
 *                      FAIL              - failure
 *    
 ******************************************************************************/

              

STATUS FreeOSDArea(TAG area_tag)
{
    STATUS retstate = OK; /* return value of the function     */ 
    
    SMWaitOnSemaphore();
    
    retstate = SMFreeOSDArea(area_tag);
    
    SMReleaseSemaphore();
    
    return (retstate);          
}

/*******************************************************************************
 *
 *  Function Name :  RequestOSDArea
 *  Description   :  Given area information this routine if possible creates
 *                   the area and returns a tag to the calling application
 *  Parameters    :  area     - information on area to be created
 *                   area_tag - returned area tag
 *  Changes       :
 *  Returns       :  status
 *                      OK                  - successful
 *                      ILLEGAL_COORDINATES - area info contains illegal co-ords
 *                      SCREEN_AREA_CLASH   - existing area prevents creation
 *                      OUT_OF_MEM          - HDI routine unable to create area
 *                      FAIL                - failure
 *    
 ******************************************************************************/

              

STATUS RequestOSDArea(const OSDAREA *area, TAG *area_tag)
{
    STATUS retstate = OK; /* return state of the function      */
    
    SMWaitOnSemaphore();
    
    retstate = SMRequestOSDArea(area, area_tag, OSD_AREA);
    
    SMReleaseSemaphore();
    
    return (retstate);
} 

/*******************************************************************************
 *
 *  Function Name :  ClearOSDArea
 *  Description   :  Given an area tag this routine clears the area
 *                   and reset any offscreen information if the area is offscreen
 *  Parameters    :  area_tag - area to be cleared
 *                   bg_colour - colour to clear area to
 *  Changes       :
 *  Returns       :  status
 *                      OK                 - successful
 *                      ILLEGAL_AREA_TAG   - area_tag specified does not exist
 *                      FAIL               - failure
 *    
 ******************************************************************************/

STATUS ClearArea(TAG area_tag, UBYTE bg_colour)
{  
    STATUS retstate; /* return value of function */ 
    
    SMWaitOnSemaphore();

    retstate = SMClearOSDArea(area_tag, bg_colour);
    
    SMReleaseSemaphore();
    
    return (retstate);
} 

/*******************************************************************************
 *
 *  Function Name :  ShowArea
 *  Description   :  Given an area tag this routine hides or shows
 *                   an area depending on the show parameter supplied.
 *  Parameters    :  area_tag - area to be hidden or shown
 *                   show     - TRUE if area to be displayed
 *                              FALSE if area to be hidden
 *  Changes       :
 *  Returns       :  status
 *                      OK                 - successful
 *                      ILLEGAL_AREA_TAG   - area_tag specified does not exist
 *                      FAIL               - failure
 *    
 ******************************************************************************/

STATUS ShowArea(TAG area_tag, BOOLEAN show)
{  
    STATUS retstate; /* return value of function */ 
    
    SMWaitOnSemaphore();
    
    retstate = SMShowArea(area_tag, show);
    
    SMReleaseSemaphore();
    
    return (retstate);
} 

STATUS InitScreenManager(void)
{
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name :  SetOSDAreaPalette
 *  Description   :  
 *  Parameters    :  area_tag - tag of an existing area
 *                   palette - palette used by osd area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - failure 
 *    
 ******************************************************************************/

STATUS SetOSDAreaPalette(TAG area_tag, const OSDYUVCOLOUR *palette)
{
    STATUS retstate=OK;

    SMWaitOnSemaphore(); 
    
    if (SMDoesAreaTagExist(area_tag) == FALSE)
    {
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {
        SMSetAreaInfo(area_tag, AI_PALETTE, (void *)palette);
    }
    
    SMReleaseSemaphore();
    
    return (retstate);
}

/*******************************************************************************
 *
 *  Function Name :  GetOSDAreaPalette
 *  Description   :  
 *  Parameters    :  area_tag - tag of an existing area
 *                   palette - palette used by osd area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - failure 
 *    
 ******************************************************************************/

STATUS GetOSDAreaPalette(TAG area_tag, OSDYUVCOLOUR **palette)
{
    STATUS retstate=OK;

    SMWaitOnSemaphore(); 
    
    if (SMDoesAreaTagExist(area_tag) == FALSE)
    {
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {
        SMGetAreaInfo(area_tag, AI_PALETTE, palette);
    }
    
    SMReleaseSemaphore();
    
    return (retstate);
}

/*******************************************************************************
 *
 *  Function Name :  GetOSDAreaWidth
 *  Description   :  
 *  Parameters    :  area_tag - tag of an existing area
 *                   width - width of OSD area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ERROR             - failure 
 *    
 ******************************************************************************/

STATUS GetOSDAreaWidth(TAG area_tag, USHORT *width)
{
    STATUS retstate=OK;

    SMWaitOnSemaphore(); 
    
    if (SMDoesAreaTagExist(area_tag) == FALSE)
    {
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {
        SMGetAreaInfo(area_tag, AI_WIDTH, width);
    }
    
    SMReleaseSemaphore();
    
    return (retstate);
}

/*******************************************************************************
 *
 *  Function Name :  GetOSDAreaHeight
 *  Description   :  
 *  Parameters    :  area_tag - tag of an existing area
 *                   height - height of OSD area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ERROR             - failure 
 *    
 ******************************************************************************/

STATUS GetOSDAreaHeight(TAG area_tag, USHORT *height)
{
    STATUS retstate=OK;

    SMWaitOnSemaphore(); 
    
    if (SMDoesAreaTagExist(area_tag) == FALSE)
    {
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {
        SMGetAreaInfo(area_tag, AI_HEIGHT, height);
    }
    
    SMReleaseSemaphore();
    
    return (retstate);
}

/*******************************************************************************
 *
 *  Function Name :  GetFreeOffscreenPosition
 *  Description   :  
 *  Parameters    :  offscreen_area - tag of an existing offscreen area
 *                   width  - width of required offscreen area
 *                   height - height of required offscreen area
 *                   x,y - allocated free position on offscreen area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ERROR             - failure 
 *    
 ******************************************************************************/
STATUS GetFreeOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT *x, USHORT *y)
{
    STATUS retstate=OK;

    SMWaitOnSemaphore(); 
    
    if (SMDoesAreaTagExist(offscreen_area) == FALSE)
    {
        /* illegal area tag */
    
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {   
        retstate = SMGetFreeOffscreenPosition(offscreen_area, width, height, x, y);
    }
    
    SMReleaseSemaphore();
    
    return (retstate);
}

/*******************************************************************************
 *
 *  Function Name :  GetFullScreenInfo
 *  Description   :  Returns the area tag and colour depth of the current full 
 *                   screen OSD (if present)
 *  Parameters    :  area_tag - tag of the full screen area
 *                   osd_cd   - the colour depth of the area
 *  Changes       :
 *  Returns       :  status
 *                      OK                  - successful
 *                      FAIL                - failure
 *    
 ******************************************************************************/

              

STATUS GetFullScreenInfo(TAG *area_tag, COLOUR_DEPTH *osd_cd)
{
    STATUS     retstate = OK;  /* return state of the function          */
    USHORT     count = 0;      /* counts matching OSD areas             */
    TAG        *temp_head;    /* used to traverse the OSD list         */ 
    AREA_INFO  ainfo;         /* area information on each area checked */
    
    SMWaitOnSemaphore();
    
    SMGetAreaInfo(NULL, AI_HEAD, &temp_head);

    while (temp_head != NULL)
    {                                   
        SMGetAreaInfo(temp_head, AI_ALL_FIELDS, &ainfo);
        if ((ainfo.ai_area_type == OSD_AREA) && (ainfo.ai_priority == APP_FL_SCRN_PRIORITY)
              && (ainfo.ai_task_id == APP_PRIORITY))
        {
            *area_tag = temp_head;
            *osd_cd = ainfo.ai_area.c4_16;
            count++;
        }
        temp_head = (TAG *)ainfo.ai_next;
    }
    if (count != 1)
    {
        retstate = FAIL;
    }
    
    SMReleaseSemaphore();
    
    return (retstate);
} 


