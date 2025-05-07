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
*  File Name           : sm_list.c
*  Author              : A.J. Goodwin
*  Originated          :
*
*  Description         : Screen Manager list file
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*               Issue             Author           Date        Time
*  $Revision:   1.4  $$Author:   DuplockP  $$Date:   Jun 11 2003 16:15:58  $
*
******************************************************************************/
                                 
    
/* include files */

#include <stdio.h>
#include <string.h> 

#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "apiscrmn.h"
#include "sm_priv.h"


/* constants */

/* static variables */

static AREA_INFO a_info[MAX_OSD_AREAS];
static AREA_INFO *head = NULL;
static AREA_INFO *tail = NULL; 

/* SCREEN MANAGER INTERNAL LIST ROUTINES */

/*******************************************************************************
 *
 *  Function Name :  SMCreateListItem
 *  Description   :  Given area information a new area item is created which can
 *                   be added to the Screen manager's AREA list.
 *  Parameters    :  new_info - information on the new item to be created.
 *                   area_tag - index of newly created area in area info array
 *  Changes       :
 *  Returns       :  status
 *                      OK                 - successful
 *                      NO_SLOTS_AVAILABLE - failure
 *    
 ******************************************************************************/

              

STATUS SMCreateListItem(const OSDAREA *new_info, TAG *area_tag)
{
    AREA_INFO *area;
    STATUS   retstate = OK; /* return status of the function */ 
    USHORT    count;         /* simple loop counter           */
    static USHORT offset = 0;
    BOOLEAN found = FALSE;  /* TRUE if free item found       */
    
    /* check for a free area */
    
    for (count = 0; count < MAX_OSD_AREAS; count++)
    {
        area = &a_info[(count + offset) % MAX_OSD_AREAS];
        if (area->ai_used == FALSE) 
        {   
            found = TRUE;
            offset++;
            break;
        }
    } 
    
    if (found == TRUE)
    { 
        /* create the list item */
        memset(area, 0, sizeof(AREA_INFO));
        
        memcpy(&area->ai_area, new_info, sizeof(OSDAREA)); 
        
        *area_tag = area;
    }
    else
    {
        retstate = NO_SLOTS_AVAILABLE;
    }
    
    return (retstate);

 } 
 
 /*******************************************************************************
 *
 *  Function Name : SMAddItemToList
 *  Description   : Given an area_tag of a newly created list item, the item
 *                  is added to the OSD area list in ascending order of
 *                  the y co-ordinate.
 *  Parameters    : area_tag - index of item to be added to OSD area list.
 *  Changes       :
 *  Returns       : No return Value
 *    
 ******************************************************************************/

              

 void SMAddItemToList(TAG area_tag)
 {
    AREA_INFO *item;  /* used to hold the area_tag as an AREA_INFO structure */ 
    AREA_INFO *place; /* used to point to place in list after which item
                       * to be inserted
                       */ 
    AREA_INFO *temp;  /* traverses through the linked list of OSD areas */
    
    /* convert area_tag to area info structure */
    
    item = (AREA_INFO *) area_tag;
    
    item->ai_next = NULL;
    item->ai_prev = NULL;
    item->ai_used = TRUE;  
      
    /* item should be inserted in ascending order of y co-ordinate */
    
    temp = head;
    place = NULL;
    
    /* traverse list until place for insertion is found */
    
    while (temp != NULL)
    {   
        if (temp->ai_area.y_start > item->ai_area.y_start)
        {
            break;
        }
                      
        place = temp;
        
        temp = temp->ai_next;
    } 
    
    
        
    if (head == NULL)
    {   
        /* empty list */
        
        head = item;
        tail = item;
    }
    else if (place == NULL)
    {
        /* adding to the start of the list */
        
        item->ai_next = head;
        head->ai_prev = item;
        
        head = item;
    } 
    else if (temp == NULL)
    {
        /* add to end of the list */ 
        
        item->ai_prev = tail;
        place->ai_next = item;
        
        tail = item;
    }
    else
    {   
        /* inserting into list  */
                                      
        item->ai_prev = place;
        item->ai_next = place->ai_next;
                                               
        if (place->ai_next != NULL)
        {
            (place->ai_next)->ai_prev = item;
        }
        place->ai_next = item;

    }

 }
  
 /*******************************************************************************
 *
 *  Function Name : SMDeleteListItem
 *  Description   : Given an area_tag of an existing list item, the item
 *                  is deleted from the Screen Manager's OSD area list.
 *  Parameters    : area_tag - item to be deleted from OSD area list.
 *  Changes       :
 *  Returns       : No return Value
 *    
 ******************************************************************************/

              

 void SMDeleteListItem(TAG area_tag)
 {
    AREA_INFO *item;     /* used to hold the area_tag as an AINFO structure */ 
     
    /* convert area_tag to area info structure */
    
   item = (AREA_INFO *) area_tag;  
                               
    /* update previous items next field (if any) */
    
    if (item->ai_prev != NULL)
    {
        (item->ai_prev)->ai_next = item->ai_next;
    }
    
    /* update next items previous field (if any) */
    
    if (item->ai_next != NULL)
    {
        (item->ai_next)->ai_prev = item->ai_prev;
    }
    
    /* update head if new item is at beginning of list */
        
    if (head == area_tag)
    {   
    
        head = item->ai_next;
    }
    
    /* update tail if new item is at end of the list */
     
    if (tail == area_tag)
    {   
    
        tail = item->ai_prev;
    }       

 }
 /*******************************************************************************
 *
 *  Function Name : SMSetAreaInfo
 *  Description   : Given an area_tag and a field the specified field is set
 *                  to the value specified in the value parameter.
 *                  
 *  Parameters    : area_tag - address of item to be added to OSD area list. 
 *                  field    - field(s) to be updated
 *  Changes       :
 *  Returns       : No return Value
 *    
 ******************************************************************************/

              

 void SMSetAreaInfo(TAG area_tag, USHORT field, void *value)
 {     
      
    AREA_INFO         *item;            /* used to hold the area_tag as an AINFO structure       */ 
    USHORT            *ushort_ptr;      /* used to derefence the void pointer to a USHORT ptr    */  
    COLOUR_DEPTH *coldep_ptr;      /* used to derefence the void pointer to a col depth ptr */ 
    enum AREA_STATUS  *area_status_ptr; /* used to derefence the void pointer to a status ptr    */
    const OSDYUVCOLOUR *palette_ptr;    /* used to derefence the void pointer to a palette ptr   */
    BOOLEAN           *boolean_ptr;     /* used to derefence the void pointer to a boolean ptr   */
    PRIORITY          *priority_ptr;    /* used to derefence the void pointer to a priority ptr  */
    UBYTE             *task_id_ptr;     /* used to derefence the void pointer to a taskid ptr    */
    AREA_TYPE         *area_type_ptr;   /* used to dereference the void pointer to an area type */
    OFFSCREEN_INFO    *offscreen_info_ptr;
  
   /* convert area_tag to area info structure */
    
    item = (AREA_INFO *) area_tag;
    
    switch (field)
    {              
    
        case AI_ALL_FIELDS:
            memcpy(item, value, sizeof(AREA_INFO));
            break;
        
        case AI_HDI_TAG: 
            item->ai_hdi_tag = (TAG) value; 
            break;
        
        case AI_X_START:
            ushort_ptr = value;
            item->ai_area.x_start = *ushort_ptr;    
            break;

        case AI_Y_START:
            ushort_ptr = value;                
            item->ai_area.y_start = *ushort_ptr; 
            break;

        case AI_WIDTH:
            ushort_ptr = value;                          
            item->ai_area.width =  *ushort_ptr; 
            break;

        case AI_HEIGHT: 
            ushort_ptr = value;               
            item->ai_area.height = *ushort_ptr; 
            break;

        case AI_COLDEPTH:
            coldep_ptr = value;               
            item->ai_area.c4_16 =  *coldep_ptr; 
            break;

        case AI_PALETTE:
            palette_ptr = value;               
            item->ai_area.palette = palette_ptr;
            break;

        case AI_QINFO:                                 
            item->ai_qinfo = (OS_EVENT *) value; 
            break;

        case AI_NEXT:                
            item->ai_next = value; 
            break;

        case AI_PREV:                          
            item->ai_prev = value; 
            break;

        case AI_STATUS:                    
            area_status_ptr = value;
            item->ai_status = *area_status_ptr;  
            break;

        case AI_USED:
            boolean_ptr = value;                
            item->ai_used = *boolean_ptr; 
            break;

        case AI_PRIORITY:
            priority_ptr = value;                        
            item->ai_priority = *priority_ptr;
            break;

        case AI_TASK_ID:
            task_id_ptr = value;                        
            item->ai_task_id = *task_id_ptr;
            break;
            
        case AI_AREA_TYPE:
            area_type_ptr = value;                        
            item->ai_area_type = *area_type_ptr;
            break;

        case AI_OFFSCREEN_INFO:
            offscreen_info_ptr = value;
            memcpy(&item->ai_offscreen_info, offscreen_info_ptr, sizeof(OFFSCREEN_INFO));
            break;

        default:
            break;
    }
 }   
 
 /*******************************************************************************
 *
 *  Function Name : SMGetAreaInfo
 *  Description   : Given an area_tag and a field the specified field is copied
 *                  to the value specified in the value parameter.
 *                  
 *  Parameters    : area_tag - address of item to be added to OSD area list. 
 *                  field    - field(s) to be retrieved
 *  Changes       :
 *  Returns       : No return Value
 *    
 ******************************************************************************/

              

 void SMGetAreaInfo(TAG area_tag, USHORT field, void *value)
 {  
    AREA_INFO *item;  /* used to hold the area_tag as an AINFO structure */
    
    /* convert area_tag to area info structure */
    
    item = (AREA_INFO *) area_tag;
    
    switch (field)
    {              
    
        case AI_ALL_FIELDS:
            memcpy(value, item, sizeof(AREA_INFO));
            break;
        
        case AI_HDI_TAG: 
            *(TAG *) value = item->ai_hdi_tag; 
            break;
        
        case AI_X_START:
            *(USHORT *) value = item->ai_area.x_start; 
            break;

        case AI_Y_START:                
            *(USHORT *) value = item->ai_area.y_start; 
            break;

        case AI_WIDTH:                          
            *(USHORT *) value = item->ai_area.width; 
            break;

        case AI_HEIGHT:                
             *(USHORT *) value = item->ai_area.height; 
            break;

        case AI_COLDEPTH:               
            *(COLOUR_DEPTH *) value = item->ai_area.c4_16; 
            break;

        case AI_PALETTE:
             *(const OSDYUVCOLOUR **) value = item->ai_area.palette; 
            break;

        case AI_QINFO:                                  
            *(OS_EVENT **) value = item->ai_qinfo; 
            break;

        case AI_NEXT:                
            *(AREA_INFO **) value = item->ai_next; 
            break;

        case AI_PREV:                          
            *(AREA_INFO **) value = item->ai_prev; 
            break;

        case AI_STATUS:           
            *(enum AREA_STATUS *) value = item->ai_status;  
            break;

        case AI_USED:                
            *(BOOLEAN *) value = item->ai_used; 
            break;

        case AI_PRIORITY:                        
            *(UBYTE *) value = item->ai_priority; 
            break;
               
        case AI_TASK_ID:                        
            *(UBYTE *) value = item->ai_task_id; 
            break;                          
                        
        case AI_AREA:                        
            memcpy(value, &(item->ai_area), sizeof(OSDAREA)); 
            break;
            
        case AI_TAG_INDEX:
            *(USHORT *) value = (USHORT) ((AREA_INFO *) area_tag - &a_info[0]);
            break; 
            
        case AI_HEAD:
            *(AREA_INFO **) value = head;
            break;                    
                   
       case AI_TAIL:
            *(AREA_INFO **) value = tail;
            break;

        case AI_AREA_TYPE:                        
            *(AREA_TYPE *) value = item->ai_area_type; 
            break;                          

        case AI_OFFSCREEN_INFO:
            memcpy(value, &(item->ai_offscreen_info), sizeof(OFFSCREEN_INFO));
            break;
            
        default:
            break;
    }
 } 

/*******************************************************************************
 *
 *  Function Name :  SMSpaceToCreate
 *  Description   :  This routine checks if there is any space in the list
 *                   to create a new area. If not it implies that the maximum
 *                   number of areas has been reached.
 *  Parameters    : 
 *  Changes       :
 *  Returns       :  
 *                      TRUE  - space to crate new area
 *                      FALSE - max number of areas reached
 *    
 ******************************************************************************/

              

BOOLEAN SMSpaceToCreate(void)
{     
    BOOLEAN  retstate = FALSE; /* return status of the function   */ 
    ULONG    count;            /* simple loop counter             */
    
    /* check for a free area */
    
    for (count = 0; count < MAX_OSD_AREAS; count++)
    {
        if (a_info[count].ai_used == FALSE) 
        {   
            retstate = TRUE;
            break;
        }
    } 
    
    return (retstate);
}
    
