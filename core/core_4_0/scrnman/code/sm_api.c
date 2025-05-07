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
*  Project Name        : Core 2.5
*  Task/Module Name    : Screen Manager
*  File Name           : sm_api.c
*  Author              : A.J. Goodwin
*  Originated          :
*
*  Description         : Screen Manager API function file 
*                        contains all the screen Manager's API routines
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*               Issue             Author           Date        Time
*  $Revision:   1.6  $$Author:   DuplockP  $$Date:   Jun 11 2003 16:29:04  $
*
******************************************************************************/
                                 
/* include files */

#include <stdio.h>

#include <string.h>  /* memcpy */

#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "apiscrmn.h" 
#include "scrnman.h" 
#include "sm_priv.h"
#include "hditype.h"
#include "hdiosd.h"

/* constants */

/* static variables */
  
/* function prototypes */

/* SCREEN MANAGER API EXTERNAL ROUTINES */ 

/*******************************************************************************
 *
 *  Function Name :  APIMoveOSDArea
 *  Description   :  Given an area tag and a set of new co-ordinates this
 *                   routine moves the area to the new co-ordinates
 *  Parameters    :  area_tag - area to be moved
 *                   new_x    - new x co-ordinate
 *                   new_y    - new y co-ordinate       
 *  Changes       :
 *  Returns       :  status
 *                      OK                  - successful
 *                      AREA_NOT_AVAILABLE  - area already in use by higher 
 *                                            priority task.
 *                      ILLEGAL_COORDINATES - area would move to illegal co-ords
 *                      ILLEGAL_AREA_TAG    - area tag does not exist
 *                      FAIL                - internal error
 *    
 ******************************************************************************/

              

STATUS APIMoveOSDArea(TAG area_tag, USHORT new_x, USHORT new_y)
{
    STATUS retstate = OK;        /* return value of the function      */             
    AREA_INFO a_info;            /* area info for passed in area      */
    TAG conflict[MAX_OSD_AREAS]; /* conflict array                    */
    USHORT num_conflicts;        /* number of items in conflict array */ 
    USHORT count;                /* simple loop counter               */
    AREA_INFO conflict_info;     /* info on a single conflicting area */
    USHORT position = 0;         /* position of the area to move in the
                                  * conflict array.
                                  */
    BOOLEAN found;               /* set to TRUE if area to move is in
                                  * conflict array
                                  */ 
	USHORT new_y_offset;         /* new_y with the API_Y_OFFSET added */
    
    SMWaitOnSemaphore(); 
    
    /* check the area tag is legal */

    if (SMDoesAreaTagExist(area_tag) == FALSE)
    {
        /* illegal area tag */
        
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {  
		new_y_offset = new_y + API_Y_OFFSET;

        /* check co-ordinates are  valid */
        
        SMGetAreaInfo(area_tag, AI_ALL_FIELDS, &a_info);
         
        a_info.ai_area.x_start = new_x; 
        a_info.ai_area.y_start = new_y_offset;

        if (DriverSupportsOSD(a_info.ai_area.c4_16, (USHORT) (a_info.ai_area.y_start + a_info.ai_area.height -1)) == FALSE)
        {
            retstate = FAIL;
        }
    
        else if (SMOSDCoordsOK(&(a_info.ai_area), 1) == FALSE)
        {
            retstate = ILLEGAL_COORDINATES;
        }
        /* Not allowed for offscreen areas */
        else if (a_info.ai_area_type != OSD_AREA)
        {
            retstate = ILLEGAL_AREA_TAG;
        }
        else
        {     
            /* determine if area can be moved */
            
            retstate = SMAreaListConflicts(&(a_info.ai_area), 1, conflict, &num_conflicts, OSD_AREA); 
            
            if (retstate == OK)
            {
            
                /* The item may clash with itself in the conflict array so remove it
                 * if it exists
                 */
            
                found = FALSE;
            
                for (count = 0; count < num_conflicts; count++)
                {
                    if (conflict[count] == area_tag)
                    {                    
                        position = count;
                        found = TRUE;
                        break; 
                    }
                }
                                    
                if (found == TRUE)
                {
                    /* delete the area to move from the conflict array */
                
                    for (count = position; count < num_conflicts - 1; count++)
                    {
                        conflict[count] = conflict[count + 1];
                    }                                         
                                
                    /* decrement the number of conflicts to take account of the removal
                     * of the area to move from the conflict array
                     */
                 
                    num_conflicts--;
                }   
            
                if (SMOkToCreate(conflict, num_conflicts, &a_info.ai_area) == FALSE)
                {
                    retstate = AREA_NOT_AVAILABLE;
                }
                else
                { 
                    /* delete lower priority conflicting areas */
                   
                    for (count = 0; count < num_conflicts; count++)
                    {       
                        SMGetAreaInfo(conflict[count], AI_ALL_FIELDS, &conflict_info);
                    
                        if (HDIDeleteOSDArea(conflict_info.ai_hdi_tag) != OK)
                        {
                            retstate = FAIL;      
                        } 
                        else
                        {   
                            /* area deleted so remove it from Screen Manager's
                             * linked list
                             */
                         
                            SMOSDAreaDeleted(&conflict[count], 1);
                        }
                    }
                
                    if (retstate == OK)
                    {
                        /* conflicting areas (if any) have been successfully deleted 
                         * so move the block
                         */
                     
                        if (HDIMoveOSDArea(a_info.ai_hdi_tag, new_x, new_y_offset) != OK)
                        {
                            retstate = FAIL;
                        }   
                        else
                        {
                            /* successfully moved so we can update the x and y fields */
                        
                            SMSetAreaInfo(area_tag, AI_X_START, &new_x);
                            SMSetAreaInfo(area_tag, AI_Y_START, &new_y_offset);  
                        
                            /* reposition item in list */
                        
                            SMDeleteListItem(area_tag);
                            SMAddItemToList(area_tag);
                        }
                    }
                }
            } 
        } 
    }
    
    SMReleaseSemaphore();
    
    return (retstate);
}


/*******************************************************************************
 *
 *  Function Name :  APIGetAreaStatus
 *  Description   :  Given an area tag this routine gets the status of the
 *                   area.
 *  Parameters    :  area_tag     - area from which to retrieve the status
 *                   area_status  - returned area status
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - area tag does not exist 
 *    
 ******************************************************************************/

              

STATUS APIGetAreaStatus(TAG area_tag, enum AREA_STATUS *area_status)
{
    STATUS retstate = OK; /* return value of the function */ 
    
    SMWaitOnSemaphore();
    
    if (area_status != NULL)
    {
    
        if (SMDoesAreaTagExist(area_tag) == FALSE)
        {
            /* illegal area tag */
        
            retstate = ILLEGAL_AREA_TAG;
        }
        else
        {   /* get the area status for the area_tag parameter */
    
           SMGetAreaInfo(area_tag, AI_STATUS, area_status);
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
 *  Function Name :  APIGetAreaPos
 *  Description   :  Given an area tag this routine gets the co-ordinates of the
 *                   area.
 *  Parameters    :  area_tag - area from which to retrieve the co-ordinates
 *                   x_start  - x co-ordinates of top left corner of area
 *                   y_start  - y co-ordinates of top left corner of area
 *                   width    - width of area
 *                   height   - height of area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - area tag does not exist 
 *    
 ******************************************************************************/

              

STATUS APIGetAreaPos(TAG area_tag, USHORT *x_start, USHORT *y_start, USHORT *width, USHORT *height)
{
    STATUS retstate = OK; /* return value of the function */ 
    
    SMWaitOnSemaphore();

    if ((x_start != NULL) && (y_start != NULL) &&
        (width != NULL) && (height != NULL))
    {
    
        if (SMDoesAreaTagExist(area_tag) == FALSE)
        {
            /* illegal area tag */
        
            retstate = ILLEGAL_AREA_TAG;
        }
        else
        {   
            /* obtain information from area_tag parameter */
        
            SMGetAreaInfo(area_tag, AI_X_START, x_start); 
            SMGetAreaInfo(area_tag, AI_Y_START, y_start);
        
            SMGetAreaInfo(area_tag, AI_WIDTH, width);
            SMGetAreaInfo(area_tag, AI_HEIGHT, height);

			/* y_start is currently in the HDI coordinate so we need to
			 * subtract the start offset to obtain the  API y co-ordinate
			 */

			*y_start -= API_Y_OFFSET;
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
 *  Function Name :  APIFreeOSDArea
 *  Description   :  Given an area tag this routine deletes the area from the display
 *  Parameters    :  area_tag - tag of area to be deleted
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - area tag does not exist
 *                      FAIL              - failure
 *    
 ******************************************************************************/

              

STATUS APIFreeOSDArea(TAG area_tag)
{
    STATUS retstate = OK; /* return value of the function     */ 
    
    SMWaitOnSemaphore();
    
    retstate = SMFreeOSDArea(area_tag);
    
    SMReleaseSemaphore();
    
    return (retstate);          
}


/*******************************************************************************
 *
 *  Function Name :  APIRequestOSDArea
 *  Description   :  Given area information this routine if possible creates
 *                   the area and returns a tag to the calling application
 *  Parameters    :  area     - information on area to be created
 *                   area_tag - returned area tag
 *  Changes       :
 *  Returns       :  status
 *                      OK                  - successful
 *                      ILLEGAL_COORDINATES - area info contains illegal co-ords
 *                      FAIL                - failure
 *    
 ******************************************************************************/

              

STATUS APIRequestOSDArea(const OSDAREA *area, TAG *area_tag)
{
   STATUS retstate = OK; /* return state of the function  */
	OSDAREA api_area;     /* copy of area to pass to API   */

    
    SMWaitOnSemaphore();

	memcpy(&api_area, area, sizeof(OSDAREA)); 

	api_area.y_start += API_Y_OFFSET;
    
    retstate = SMRequestOSDArea(&api_area, area_tag, OSD_AREA);
    
    SMReleaseSemaphore();
    
    return (retstate);
} 

/*******************************************************************************
 *
 *  Function Name :  APIShowArea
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

              

STATUS APIShowArea(TAG area_tag, BOOLEAN show)
{
    STATUS retstate; /* return value of function */ 
    
    SMWaitOnSemaphore();
    
    retstate = SMShowArea(area_tag, show);
    
    SMReleaseSemaphore();
    
    return (retstate);  
}

/*******************************************************************************
 *
 *  Function Name :  APIRequestOffscreenArea
 *  Description   :  Given area information this routine if possible creates
 *                   the offscreen area and returns a tag to the calling application
 *  Parameters    :  area     - information on offscreen area to be created
 *                   area_tag - returned area tag
 *  Changes       :
 *  Returns       :  status
 *                      OK                  - successful
 *                      ILLEGAL_COORDINATES - area info contains illegal co-ords
 *                      FAIL                - failure
 *    
 ******************************************************************************/

STATUS APIRequestOffscreenArea(const OSDAREA *area, TAG *area_tag)
{
    STATUS retstate = OK; /* return state of the function  */
    OSDAREA api_area;     /* copy of area to pass to API   */

    SMWaitOnSemaphore();

    memcpy(&api_area, area, sizeof(OSDAREA)); 

    api_area.y_start += API_Y_OFFSET;

    retstate = SMRequestOSDArea(&api_area, area_tag, OFFSCREEN_AREA);

    SMReleaseSemaphore();

    return (retstate);
} 

/*******************************************************************************
 *
 *  Function Name :  APIGetFreeOffscreenPosition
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
STATUS APIGetFreeOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT *x, USHORT *y)
{
    STATUS retstate = OK; /* return value of the function */ 
    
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

STATUS APIReleaseOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT x, USHORT y)
{
    STATUS retstate = OK; /* return value of the function */ 
    
    SMWaitOnSemaphore();

    if (SMDoesAreaTagExist(offscreen_area) == FALSE)
    {
        /* illegal area tag */
    
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {   
        retstate = SMReleaseOffscreenPosition(offscreen_area, width, height, x, y);
    }

    SMReleaseSemaphore();
    
    return (retstate);
}

/* Shelled for the meoment until new version of screen manager */
STATUS CoreMoveOSDArea(TAG area_tag, USHORT new_x, USHORT new_y)
{
    return(APIMoveOSDArea(area_tag, new_x, new_y));
}

/* Shelled for the meoment until new version of screen manager */
STATUS GetAreaPos(TAG area_tag, USHORT *x_start, USHORT *y_start, USHORT *width, USHORT *height)
{
    return(APIGetAreaPos(area_tag, x_start, y_start, width, height));
}



