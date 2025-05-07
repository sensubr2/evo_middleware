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
*  File Name           : sm_inter.c
*  Author              : A.J. Goodwin
*  Originated          :
*
*  Description         : Screen Manager internal routines
*                        only available to the Screen Manager
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*               Issue             Author           Date        Time
*  $Revision:   1.21  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:24  $
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiosd.h"
#include "hdivideo.h"
#include "hdifront.h"
#include "hdiscart.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apiscrmn.h"
#include "apievent.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "ca_core.h"
#include "database.h"
#include "xt_t048.h"
#include "xconn.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "svmcontext.h"

/* Intramodule includes */
#include "sm_priv.h"

/* constants */

#define FINGERPRINT_OFFSET 2 /* coords reserved for finger-printing only */

#define FULL_SCREEN_OSD(area)\
    (                           \
        (area->x_start == 0) && \
        (area->width == 720) && \
        (area->y_start <= 4) && \
        (area->height >= 476)   \
    )

/* static variables */

static OS_EVENT *sem_id; /* holds the semaphore which allows the
                          * Screen Manager API routines
                          */
static BOOLEAN support_625 = TRUE;
static COLOUR_DEPTH supported_depth = SIXTEEN_COLOURS;
static BOOLEAN SMRequestedAreaConflict(const OSDAREA *a_info1, TAG area_tag2);
static STATUS SMGetFreeOffscreenPositionFromArea(AREA_INFO *area_info, USHORT width, USHORT height, USHORT *x, USHORT *y);
static STATUS SMReleaseOffscreenPositionFromArea(AREA_INFO *area_info, USHORT width, USHORT height, USHORT x, USHORT y);

extern void FP_BitmapRemoved(TAG tag);

/* Imported to know the line standard when the decoder is not assigned to any xconnection */
extern STATUS GetDefLineStandard( DEF_LINE_STD *def_standard );
extern CORE_CONFIG_PARAMS core_config_params;

/*******************************************************************************
 *
 *  Function Name : DriverSupportsOSD
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 *
 ******************************************************************************/

BOOLEAN DriverSupportsOSD(COLOUR_DEPTH depth, USHORT end_y)
{
  BOOLEAN ret_val = TRUE;

  if ((supported_depth == FOUR_COLOURS) && (depth == SIXTEEN_COLOURS))
  {
      ret_val = FALSE;
  }
  else if ((supported_depth == SIXTEEN_COLOURS) && (depth == TWO_FIVE_SIX_COLOURS))
  {
      ret_val = FALSE;
  }
  else if ( (support_625 == FALSE) && (end_y > MAX_NTSC_Y_COORDS) )
  {
      ret_val = FALSE;
  }

  return (ret_val);
}

/*******************************************************************************
 *
 *  Function Name : CORESetOSDCapability
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 *
 ******************************************************************************/

HDI_STATUS CORESetOSDCapability (BOOLEAN OSD_625_line, COLOUR_DEPTH supported_colours)
{
  HDI_STATUS ret_status = OK;

#ifndef HDI2 /* HDI2 knows nothing about 256 colours */
  if (
      ( (supported_colours == FOUR_COLOURS) ||
        (supported_colours == SIXTEEN_COLOURS) ||
        (supported_colours == TWO_FIVE_SIX_COLOURS)) &&
      ( (OSD_625_line == TRUE) || (OSD_625_line == FALSE) )
     )
#else
  if (
      ( (supported_colours == FOUR_COLOURS) ||
        (supported_colours == SIXTEEN_COLOURS)) &&
      ( (OSD_625_line == TRUE) || (OSD_625_line == FALSE) )
     )
#endif
  {
    support_625 = OSD_625_line;
    supported_depth = supported_colours;
  }
  else
  {
    ret_status = PARAMETER_ERROR;
  }

  return (ret_status);
}

/* SCREEN MANAGER INTERNAL ROUTINES */


/*******************************************************************************
 *
 *  Function Name : SMDoesAreaTagExist
 *  Description   : Given an area tag this routine determines whether
 *                  the area tag exist in the list of OSD areas.
 *  Parameters    : area_tag - area identifier
 *  Changes       :
 *  Returns       : TRUE  - if the area exists in the lst
 *                  FALSE - if area does not exist
 *
 ******************************************************************************/



BOOLEAN SMDoesAreaTagExist(TAG area_tag)
{

    USHORT tag_index;           /* value held in area_tag      */
    BOOLEAN retvalue = FALSE;   /* return value of the routine */
    BOOLEAN used_value;         /* area_tag info free value    */

    if ( area_tag != (TAG)0 )
    {
        /* convert tag value to index compatible type */

        SMGetAreaInfo(area_tag, AI_TAG_INDEX, &tag_index);

        if (tag_index > MAX_OSD_AREAS)
        {
            /* illegal tag value */

            retvalue = FALSE;
        }
        else
        {
            SMGetAreaInfo(area_tag, AI_USED, &used_value);

            retvalue = used_value;
        }
    }

    return (retvalue);
}

/******************************************************************************
 *
 *  Function Name : SMOKToCreate
 *  Description   : This routine determines whether there are any areas
 *                  in the conflict array that have a higher or equal
 *                  priority than the current tasks priority. In which
 *                  case the new area cannot be created
 *  Parameters    : conflicts - array of conflicting areas
 *                  num_areas - number of areas in conflict array
 *  Changes       :
 *  Returns       : TRUE  - if creation allowable
 *                  FALSE - if creation not allowed due to higher or equal
 *                          priority area existing in conflict array.
 *
 ******************************************************************************/



BOOLEAN SMOkToCreate(TAG *conflicts, USHORT num_areas, const OSDAREA *area)
{
    USHORT   count;         /* simple loop counter                */
    PRIORITY curr_priority; /* priority of the current task       */
    PRIORITY priority;      /* priority of task in conflict array */
    BOOLEAN  finished;      /* used to break out of for loop      */
    BOOLEAN  retvalue;      /* return value of the routine        */


    curr_priority = SMGetCurrTaskPriority(area);

    finished = FALSE;

    /* check all areas in conflict array */

    for (count = 0; (count < num_areas) && (finished == FALSE); count ++)
    {
        SMGetAreaInfo(conflicts[count], AI_PRIORITY, &priority);

        /* check if priority of area is >= current tasks priority
         * A lower value indicates a higher priority
         */

        if (priority <= curr_priority)
        {
            finished = TRUE;
        }
    }

    if (finished == TRUE)
    {
        retvalue = FALSE;
    }
    else
    {
        retvalue = TRUE;
    }

    return (retvalue);
}

/******************************************************************************
 *
 *  Function Name : SMOSDAreaDeleted
 *  Description   : Given a tag array this routine deletes the areas
 *                  in the array from the OSD  area  list.
 *                  The AREA DELETED message is also sent to the task
 *                  owning the area.
 *  Parameters    : area_tag  - area tag array
 *                  num_areas - number of areas in the array
 *  Changes       :
 *  Returns       : No return value
 *
 ******************************************************************************/



STATUS SMOSDAreaDeleted(TAG *area_tag, USHORT num_areas)
{
    STATUS retstate = OK; /* return state of the routine               */
    USHORT count;         /* simple loop counter                       */
    STATUS status;        /* return value of SMSendMessage routine     */
    BOOLEAN used_state;   /* used to set the used state to FALSE       */

    for (count = 0; count < num_areas; count++)
    {
        status = SMSendMessage(area_tag[count]);

        if (status == OK)
        {
            /* deleted message sent OK so delete area */

            SMDeleteListItem(area_tag[count]);

            used_state = FALSE;
            SMSetAreaInfo(area_tag[count], AI_USED, &used_state);
        }
        else
        {
            /* failed to send the deleted message */

            retstate = FAIL;
            break;
        }

    }

    return (retstate);
}

/******************************************************************************
 *
 *  Function Name : SMOSDCoordsOK
 *  Description   : Given an array of area information structures this routine
 *                  determines whether the co-ordinates are valid.
 *  Parameters    : area      - area information array
 *                  num_areas - number of areas in array
 *  Changes       :
 *  Returns       : TRUE  - if all co-ordinates are legal
 *                  FALSE - if any coordinate is illegal
 *
 ******************************************************************************/



BOOLEAN SMOSDCoordsOK(const OSDAREA *area, USHORT num_areas)
{
    USHORT   count;         /* simple loop counter                        */
    BOOLEAN  legal;         /* set to FALSE if any co-ordinate is illegal */
    BOOLEAN  retvalue;      /* return value of the routine                */
    USHORT   xmin;          /* minimum x co-ordinate value of area        */
    USHORT   ymin;          /* minimum y co-ordinate value of area        */
    USHORT   xmax;          /* maximum x co-ordinate value of area        */
    USHORT   ymax;          /* maximum y co-ordinate value of area        */
    USHORT   start_min;     /* minimum legal value for x and y co-ords    */
    USHORT   start_x_max;   /* maximum legal x value                      */
    USHORT   start_y_max;   /* maximum legal y value                      */
    PRIORITY task_priority; /* holds the current task id (priority)       */
    VIDEO_STATUS vstate;        /* holds the current video status attributes  */
    USHORT   max_lines;     /* max number of usable video lines           */
    DEF_LINE_STD def_standard;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    legal = TRUE;

    for (count = 0; (count < num_areas) && (legal == TRUE); count ++)
    {
        if ((area[count].height == 0) || (area[count].width == 0))
        {
            /* illegal to have height or width = 0 */

            legal = FALSE;
        }
        else
        {
            xmin   = area[count].x_start;
            ymin   = area[count].y_start;
            ymax   = area[count].y_start + area[count].height - 1;
            xmax   = area[count].x_start + area[count].width - 1;

            /* This is necessary with xconnections because if the decoder is not
            assigned, this function is returned error. So, in that case, we asign
            the default number of lines stored in NVRAM */
            if (HDIGetVideoStatusXt (decoder,&vstate) == OK)
            {
                if ( (vstate.frame_rate == FR_25HZ) || (vstate.frame_rate == FR_50HZ) )
                {
                    max_lines = MAX_PAL_Y_COORDS;
                }
                else
                {
                    max_lines = MAX_NTSC_Y_COORDS;
                }
            }
            else
            {
                GetDefLineStandard(&def_standard);
                if (def_standard == dls_625_line)
                {
                    max_lines = MAX_PAL_Y_COORDS;
                }
                else
                {
                    max_lines = MAX_NTSC_Y_COORDS;
                }
            }


            /* if the current request is from fingerprinting it is allowed
             * to write on the top and bottom two lines of the screen
             */

            task_priority = SMGetCurrTaskPriority(area);

            if (task_priority == FPT_SCRN_PRIORITY)
            {
                /* finger printing task */

                start_min = 0;
                start_y_max = max_lines;
                start_x_max = MAX_X_COORDS;
            }
            else
            {
                /* non fingerprinting task access */

                start_min = FINGERPRINT_OFFSET + API_Y_OFFSET;
                start_x_max = MAX_X_COORDS;
                start_y_max = max_lines - FINGERPRINT_OFFSET + API_Y_OFFSET;
            }

            /* check the co-ordinates */

            if (((xmax <= start_x_max) && (xmin < xmax)) &&
                ((ymin >= start_min) && (ymax <= start_y_max) && (ymin < ymax)))
            {
                legal = TRUE;
            }
            else
            {
                legal = FALSE;
            }
        }

    }
    retvalue = legal;

    return (retvalue);
}


/******************************************************************************
 *
 *  Function Name : SMCreateOSDArea
 *  Description   : Given an area information structureand a list of conflicting
 *                  areas determines whether the area can be created and if
 *                  possible creates the area.
 *  Parameters    : area      - area information on requested area
 *                  conflict  - array of conflicting areas (tags)
 *                  num_areas - number of areas in array
 *                  area_tag  - tag of successfully created area
 *  Changes       :
 *  Returns       : OK                - successful
 *                  SCREEN_AREA_CLASH - existing area prevents creation
 *                  OUT_OF_MEM        - HDI routine unable to create area
 *                  FAIL              - area not created
 *
 ******************************************************************************/



STATUS SMCreateOSDArea(const OSDAREA *area, TAG *conflict, USHORT num_areas, TAG *area_tag, AREA_TYPE area_type)
{
    USHORT count;                /* simple loop counter            */
    STATUS retstate = OK;        /* return value of the routine    */
    TAG    hdi_tag;              /* tag to use in HDI routines     */
    STATUS hdi_state;            /* return status of an area       */
    TAG    hdi_new_tag;          /* new areas hdi tag              */
    OS_EVENT  *qinfo;            /* message queue for current task */
    PRIORITY curr_priority;      /* current tasks priority         */
    UBYTE curr_task_id;          /* the current task identifier    */
    enum AREA_STATUS new_status; /* new status of the area         */

    /* check that the area to create has a higher priority than all of
     * the other areas in the conflict array.
     */

     if (SMOkToCreate(conflict, num_areas, area) == TRUE)
     {
         /* ok to create so delete areas in conflict array */

         for (count = 0; count < num_areas; count ++)
         {
             SMGetAreaInfo(conflict[count], AI_HDI_TAG, &hdi_tag);

             if (SMOSDAreaDeleted(&conflict[count], 1) == OK)
             {
                 if (HDIDeleteOSDArea(hdi_tag) != OK)
                 {
                     retstate = FAIL;
                     break;
                 }
             }
             else
             {
                 retstate = FAIL;
                 break;
             }
         }

         if (retstate == OK)
         {
             /* check there is room for new area in  OSD Area list
              * if not we must have the max number of areas so fail
              */

             if (SMSpaceToCreate() == TRUE)
             {
                 /* create the area */

                 if (area_type == OFFSCREEN_AREA)
                 {
#ifndef HDI2
                     hdi_state = (STATUS) HDICreateOSDArea((USHORT)(area->x_start + BG_PAGE_X_ADDRESS),
                                                  (USHORT)(area->y_start + BG_PAGE_Y_ADDRESS),
                                                  area->width,    area->height,
                                                  area->c4_16,  (OSDYUVCOLOUR*) area->palette,
                                                  &hdi_new_tag);
#else
                     hdi_state = ILLEGAL_FEATURE;
#endif
                 }
                 else
                 {
                     hdi_state = (STATUS) HDICreateOSDArea(area->x_start,  area->y_start,
                                                  area->width,    area->height,
                                                  area->c4_16,  (OSDYUVCOLOUR*) area->palette,
                                                  &hdi_new_tag);
                 }

                 if (hdi_state == OK)
                 {
                     /* area can now be added to the Screen Manager's linked list
                      * of OSD areas
                      */

                     if (SMCreateListItem(area, area_tag) == OK)
                     {
                         SMAddItemToList(*area_tag);

                         qinfo = SMGetCurrTaskMessageQ();

                         SMSetAreaInfo(*area_tag, AI_HDI_TAG, hdi_new_tag);
                         SMSetAreaInfo(*area_tag, AI_QINFO, qinfo);

                         curr_priority = SMGetCurrTaskPriority(area);

                         SMSetAreaInfo(*area_tag, AI_PRIORITY, &curr_priority);

                         curr_task_id = OSGetTaskID();

                         SMSetAreaInfo(*area_tag, AI_TASK_ID, &curr_task_id);

                         new_status = AS_HIDDEN;
                         SMSetAreaInfo(*area_tag, AI_STATUS, &new_status);

                         SMSetAreaInfo(*area_tag, AI_AREA_TYPE, &area_type);
                     }
                     else
                     {
                         /* area could not be added to linked list of OSD areas so
                          * delete it
                          */

                         (void) HDIDeleteOSDArea(hdi_new_tag);

                         retstate = FAIL;
                     }
                 }
                 else
                 {
                     retstate = OUT_OF_MEM;
                 }
             }
             else
             {
                 /* no room left in OSD area list */

                 retstate = FAIL;
             }
         }
     }
     else
     {
         retstate = SCREEN_AREA_CLASH;
     }

     return (retstate);
}

/*******************************************************************************
 *
 *  Function Name : SMRequestedAreaConflict
 *  Description   : Given the tags of two areas it decides whether these two
 *                  areas conflict.
 *                  An area conflicts with another area if it shares any
 *                  horizontal lines.
 *
 *  Parameters    : area_info1 - first area to compare
 *                  area_tag   - second area tag to compare
 *  Changes       :
 *  Returns       : TRUE  - if the areas overlap
 *                  FALSE - if areas do not overlap
 *
 ******************************************************************************/



static BOOLEAN SMRequestedAreaConflict(const OSDAREA *a_info1, TAG area_tag2)
{

    AREA_INFO a_info2;  /* area information of area_tag2     */
    USHORT    y1_tl;    /* top left y coord of area_tag1     */
    USHORT    y1_br;    /* bottom right y coord of area_tag1 */
    USHORT    y2_tl;    /* top left y coord of area_tag2     */
    USHORT    y2_br;    /* bottom right y coord of area_tag2 */
    BOOLEAN   retvalue; /* return value of routine           */

    /* retrieve the are information from the OSD area list */

    SMGetAreaInfo(area_tag2, AI_ALL_FIELDS, &a_info2);

    /* find top left and bottom right coords of areas */

    y1_tl = a_info1->y_start;
    y1_br = a_info1->y_start + a_info1->height - 1;

    y2_tl = a_info2.ai_area.y_start;
    y2_br = a_info2.ai_area.y_start + a_info2.ai_area.height - 1;

    /* check if horizontal lines overlap */

    if ((y1_br < y2_tl) || (y1_tl > y2_br))
    {
       retvalue = FALSE;
    }
    else
    {
       retvalue = TRUE;
    }
    return (retvalue);
 }


/******************************************************************************
 *
 *  Function Name : SMAreaListConflicts
 *  Description   : Given an area information array this routine determines
 *                  whether the areas conflict with any of the existing areas.
 *                  An array of conflicting areas is returned.
 *
 *  Parameters    : area         - area information array of areas to be created
 *                  num_areas    - number of areas in array
 *                  conflict     - array of conflicting areas
 *                  num_conflcts - number of conflicting areas
 *                  area_type    - area type (OSD or offscreen)
 *  Changes       :
 *  Returns       : OK   - successful no other return code if driver not used to determine overlap
 *
 *
 ******************************************************************************/

STATUS SMAreaListConflicts(const OSDAREA *area, USHORT num_areas, TAG *conflict, USHORT *num_conflicts, AREA_TYPE area_type)
{

    USHORT     count;      /* simple loop counter                   */
    AREA_INFO  *temp_head; /* used to traverse the OSD list         */
    BOOLEAN    finished;   /* used to break out of the for loop     */
    AREA_INFO  ainfo;      /* area information on each area checked */

    SMGetAreaInfo(NULL, AI_HEAD, &temp_head);

    *num_conflicts = 0;

    /* loop through the existing list of OSD areas */

    while (temp_head != NULL)
    {
        SMGetAreaInfo(temp_head, AI_ALL_FIELDS, &ainfo);

        finished = FALSE;

        /* only check area for conflict if they exist on the same page
         * i.e. not one area on the foreground only and the other on the
         * background only
         */
        if (((area_type == OSD_AREA) && (ainfo.ai_area_type == OSD_AREA))
            || ((area_type == OFFSCREEN_AREA) && (ainfo.ai_area_type == OFFSCREEN_AREA)))
        {
            for (count = 0; (count < num_areas) && (finished == FALSE); count++)
            {
                /* check each passed in area for a conflict with existing area */

                if (SMRequestedAreaConflict(&area[count], (TAG) &ainfo) == TRUE) /* Note Not (TAG*)  */
                {
                    /* area conflicts so add to conflict array */

                    conflict[*num_conflicts] = temp_head;
                    (*num_conflicts)++;
                    finished = TRUE;
                }
            }
        }

        temp_head =  ainfo.ai_next;
    }

    return (OK);
}


/******************************************************************************
 *
 *  Function Name : SMSendMessage
 *  Description   : Given an area tag this routine sends an EV_OSDAREA_DELETED
 *                  deleted message to the task owning the area
 *
 *  Parameters    : area_tag     - area whose owning task is to be sent an event
 *                                 message
 *  Changes       :
 *  Returns       : OK   - successful
 *                  FAIL - failed to send message
 *
 ******************************************************************************/



STATUS SMSendMessage(TAG area_tag)
{
    STATUS              retstate = OK; /* return state of the routine      */
    OS_EVENT            *qinfo;        /* queue identifier                 */
    PL_OSDAREA_DELETED  payload;       /* payload of area deleted message  */
    STATUS              status;        /* return value from OSQEasyPost    */
    ULONG               return_event;  /* event sent to synchronous mailbox
                                        * should be EV_OSDAREA_ACK
                                        */
    UBYTE               dest_task_id;  /* task to send deleted message to  */
    UBYTE               curr_task_id;  /* the current tasks id             */
    ULONG               event_id;      /* deleted event to be sent to task */

    SMGetAreaInfo(area_tag, AI_TASK_ID, &dest_task_id);

    curr_task_id = OSGetTaskID();

    /* only send the message if the current task does not own the area i.e.
     * if we have deleted another task's OSD area
     */

    if (curr_task_id != dest_task_id)
    {
        /* choose area deleted event to be sent
         * (event id is different for each task)
         */

        switch (dest_task_id)
        {
            case APP_PRIORITY:
               event_id = EV_OSDAREA_DELETED;
               qinfo = APP_EV_QUEUE;
               break;

#ifdef ENABLE_SUBT_SUPPORT
            case SUB_PRIORITY:
               event_id = EV_OSDAREA_DELETED;
               qinfo = SUB_EV_QUEUE;
               break;
#endif /* ENABLE_SUBT_SUPPORT */

            default:
               /* the area must belong to fingerprinting */
               event_id = 0x0000;
               qinfo = NULL;
               /* call the CASM function */
               FP_BitmapRemoved(area_tag);
               break;
        }

        /* create message to be sent */
        if(event_id)
        {
            payload.area_tag = area_tag;

            status = OSQEasyPostSync((void *) &payload, sizeof(PL_OSDAREA_DELETED), qinfo, curr_task_id,
                        dest_task_id, event_id, &return_event, NULL, 0);

            if (status != OK)
            {
                /* message not sent so FAIL the routine */

                retstate = FAIL;
            }
        }
    }

    return (retstate);
}

/******************************************************************************
 *
 *  Function Name : SMGetCurrTaskPriority
 *  Description   : This routine determines the screen priority of the currently
 *                : running task.  If the task priority does not correspond to
 *                : the appllication or subtitlesd, the fingerprinting screen
 *                : priority is used
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Priority of the current task
 *
 ******************************************************************************/
PRIORITY SMGetCurrTaskPriority(const OSDAREA *area)
{
    PRIORITY retvalue; /* return value of the function */
    UBYTE    taskid;   /* currently running task id    */

    taskid = OSGetTaskID();

    switch (taskid)
    {
        case APP_PRIORITY:
            if (FULL_SCREEN_OSD(area))
            {
                retvalue = APP_FL_SCRN_PRIORITY;
            }
            else
            {
                /* only part screen */
                if (TRUE == (BOOLEAN) core_config_params.hi_prio_fprint_enabled)
                {
                    /* high priority fprint is enabled */
                    retvalue = APP_PT_SCRN_PRIORITY;
                }
                else
                {
                    retvalue = APP_FL_SCRN_PRIORITY;
                }
            }
            break;

#ifdef ENABLE_SUBT_SUPPORT
        case SUB_PRIORITY:
           retvalue = SUB_SCRN_PRIORITY;
           break;
#endif /* ENABLE_SUBT_SUPPORT */

        default:
           retvalue = FPT_SCRN_PRIORITY;
           break;
    }

   return (retvalue);
}

/******************************************************************************
 *
 *  Function Name : SMGetCurrTaskMessageQ
 *  Description   : This routine returns the queue information for the currently
 *                  running task.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : queue information for the current task
 *
 ******************************************************************************/



OS_EVENT *SMGetCurrTaskMessageQ(void)
{

    OS_EVENT *retvalue; /* return value of the function */
    PRIORITY taskid;    /* currently running task id    */

    taskid = OSGetTaskID();

    switch (taskid)
    {
        case APP_PRIORITY:
           retvalue = APP_EV_QUEUE;
           break;

#ifdef ENABLE_SUBT_SUPPORT
        case SUB_PRIORITY:
           retvalue = SUB_EV_QUEUE;
           break;
#endif /* ENABLE_SUBT_SUPPORT */

        default:
            /* the area belongs to the fingerprinting
               which has no queue */
           retvalue = NULL;
           break;
    }

   return (retvalue);

}


/*******************************************************************************
 *
 *  Function Name :  SMFreeOSDArea
 *  Description   :  Given an area tag this routine deletes the area from the display
 *  Parameters    :  area_tag - tag of area to be deleted
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ILLEGAL_AREA_TAG  - area tag does not exist
 *                      FAIL              - failure
 *
 ******************************************************************************/



STATUS SMFreeOSDArea(TAG area_tag)
{
    STATUS retstate = OK; /* return value of the function     */
    TAG  hdi_tag;         /* tag to be passed to HDI routines */


    if (SMDoesAreaTagExist(area_tag) == FALSE)
    {
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {
        /* area tag is legal */


        SMGetAreaInfo(area_tag, AI_HDI_TAG, &hdi_tag);

        if (SMOSDAreaDeleted(&area_tag, 1) != OK)
        {
            /* failed to send deleted message */

            retstate = FAIL;
        }
        else
        {
            /* area has been deleted from the Screen Manager's list
             * so delete it from the chip
             */

            if (HDIDeleteOSDArea(hdi_tag) != OK)
            {
                retstate = FAIL;
            }
        }
    }

    return (retstate);
}

/*******************************************************************************
 *
 *  Function Name :  SMRequestOSDArea
 *  Description   :  Given area information this routine if possible creates
 *                   the area and returns a tag to the calling application
 *  Parameters    :  area     - information on area to be created
 *                   area_tag - returned area tag
 *                   area_type - type of area (OSD or offscreen)
 *  Changes       :
 *  Returns       :  status
 *                      OK                  - successful
 *                      ILLEGAL_COORDINATES - area info contains illegal co-ords
 *                      SCREEN_AREA_CLASH   - existing area prevents creation
 *                      OUT_OF_MEM          - HDI routine unable to create area
 *                      FAIL                - failure
 *
 ******************************************************************************/



STATUS SMRequestOSDArea(const OSDAREA *area, TAG *area_tag, AREA_TYPE area_type)
{
    STATUS retstate = OK;           /* return state of the function      */
    TAG    conflict[MAX_OSD_AREAS]; /* array of conflicting areas        */
    USHORT num_conflicts;           /* number of items in conflict array */


    if ((area != NULL) && (area_tag != NULL))
    {

        /* check for illegal palette and illegal colour depth */

#ifndef HDI2
        if  ((area->palette != NULL) &&
            ((area->c4_16 == FOUR_COLOURS) || (area->c4_16 == SIXTEEN_COLOURS) ||
            (area->c4_16 == TWO_FIVE_SIX_COLOURS)))
#else
        if ((area->palette != NULL) &&
        ((area->c4_16 == FOUR_COLOURS) || (area->c4_16 == SIXTEEN_COLOURS)))
#endif
        {
            /* change  area into an area_info structure */

            if (DriverSupportsOSD((COLOUR_DEPTH)area->c4_16, (USHORT) (area->y_start + area->height -1)) == FALSE)
            {
                retstate = FAIL;
            }
            else if (SMOSDCoordsOK(area, (USHORT) 1) == FALSE)
            {
                retstate = ILLEGAL_COORDINATES;
            }
            else
            {
                retstate = SMAreaListConflicts(area, 1, conflict, &num_conflicts, area_type);

                if (retstate == OK)
                {
                    retstate = SMCreateOSDArea(area, conflict, num_conflicts, area_tag, area_type);
                }
            }
        } /* end palette and colour depth check */
        else
        {
            retstate = FAIL;
        }
    }
    else
    {
        retstate = FAIL;
    }



    return (retstate);
}

/*******************************************************************************
 *
 *  Function Name :  SMShowArea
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



STATUS SMShowArea(TAG area_tag, BOOLEAN show)
{
         STATUS      retstate = OK;  /* return value of the function */
    enum AREA_STATUS status;         /* current status of area       */
         TAG         hdi_tag;        /* hdi tag of area              */
         STATUS      hdi_status;     /* hdi function return status   */
    enum AREA_STATUS new_status;     /* new status of the area       */
    AREA_TYPE area_type;             /* area type - osd or offscreen */

    if (SMDoesAreaTagExist(area_tag) == FALSE)
    {
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {
        SMGetAreaInfo(area_tag, AI_AREA_TYPE, &area_type);
        if (area_type == OSD_AREA)
        {
            SMGetAreaInfo(area_tag, AI_STATUS, &status);

            if (((status == AS_ON_SCREEN) && (show == FALSE)) ||
                ((status == AS_HIDDEN) && (show == TRUE)))
            {
                /* area status needs to be set */

                SMGetAreaInfo(area_tag, AI_HDI_TAG, &hdi_tag);

                if (show == TRUE)
                {
                    /* show the area */

                    hdi_status = (STATUS)HDIShowOSDArea(hdi_tag);

                    if (hdi_status != OK)
                    {
                        retstate = FAIL;
                    }
                }
                else
                {
                    /* hide the area */

                    hdi_status = (STATUS)HDIHideOSDArea(hdi_tag);

                    if (hdi_status != OK)
                    {
                        retstate = FAIL;
                    }
                }

                if (retstate == OK)
                {

                    /* update the areas status field */

                    if (show == TRUE)
                    {
                        new_status = AS_ON_SCREEN;
                        SMSetAreaInfo(area_tag, AI_STATUS, &new_status);
                    }
                    else
                    {
                        new_status = AS_HIDDEN;
                        SMSetAreaInfo(area_tag, AI_STATUS, &new_status);
                    }
                }
            }
        }
        else
        {
            /* it's illegal to try and show an offscreen area */
            retstate = FAIL;
        }
    }

    return (retstate);
}

/*******************************************************************************
 *
 *  Function Name :  SMClearOSDArea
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

STATUS SMClearOSDArea(TAG area_tag, UBYTE bg_colour)
{
    AREA_INFO area_info;        /* area info for passed in area      */
    STATUS retstate; /* return value of function */
    TAG    hdi_tag;              /* tag to use in HDI routines     */
    OFFSCREEN_INFO offscreen_info;

    if (SMDoesAreaTagExist(area_tag) == FALSE)
    {
        retstate = ILLEGAL_AREA_TAG;
    }
    else
    {
        /* area tag is legal */
        SMGetAreaInfo(area_tag, AI_HDI_TAG, &hdi_tag);
        (void) HDIClearOSDArea(hdi_tag, bg_colour);

        /* reset offscreen area information if area is offscreen */
        SMGetAreaInfo(area_tag, AI_ALL_FIELDS, &area_info);
        if (area_info.ai_area_type == OFFSCREEN_AREA)
        {
            while(area_info.ai_offscreen_info.positions)
            {
                OFFSCREEN_POSITION *oldpos = area_info.ai_offscreen_info.positions;
                /* Clean up any outstanding positions, to prevent a memory leak.*/
                SMReleaseOffscreenPosition(area_tag,
                                           area_info.ai_offscreen_info.positions->width,
                                           area_info.ai_offscreen_info.positions->height,
                                           area_info.ai_offscreen_info.positions->x,
                                           area_info.ai_offscreen_info.positions->y);
                SMGetAreaInfo(area_tag, AI_OFFSCREEN_INFO, &area_info.ai_offscreen_info);
                if(area_info.ai_offscreen_info.positions == oldpos)
                {
                    SCRNMAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SMClearOSDArea", "Failed to free offscreen area list!\n"));
                    break;
                }
            }
            offscreen_info.positions = NULL;
            offscreen_info.x_start = area_info.ai_area.x_start;
            offscreen_info.y_start = area_info.ai_area.y_start;
            offscreen_info.y_next = area_info.ai_area.y_start;
            SMSetAreaInfo(area_tag, AI_OFFSCREEN_INFO, &offscreen_info);
        }
        retstate = OK;
    }

    return (retstate);
}

/******************************************************************************
 *
 *  Function Name : SMWaitOnSemaphore
 *  Description   : This routine creates the semaphore if not already
 *                  created and then waits on it until it is free
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : No return value
 *
 ******************************************************************************/

void SMWaitOnSemaphore(void)
{
    static BOOLEAN initialised = FALSE; /* ensures semaphore created only once */
           UBYTE    err;                /* returned error code from OSSemPend  */

    /* create and initialise the semaphore only once */

    if (initialised == FALSE)
    {
        sem_id = OSSemCreate(1);

        initialised = TRUE;
    }

    OSSemPend(sem_id, 0, &err);

}

/******************************************************************************
 *
 *  Function Name : SMReleaseSemaphore
 *  Description   : This routine releases the semaphore by setting its value to
 *                  0
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : No return value
 *
 ******************************************************************************/

void SMReleaseSemaphore(void)
{

    OSSemPost(sem_id);
}



/*******************************************************************************
 *
 *  Function Name :  SMGetFreeOffscreenPosition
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
STATUS SMGetFreeOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT *x, USHORT *y)
{
    STATUS retstate = OK; /* return value of the function */

    AREA_INFO area_info;
    SMGetAreaInfo(offscreen_area, AI_ALL_FIELDS, &area_info);

    retstate = SMGetFreeOffscreenPositionFromArea(&area_info, width, height, x, y);
    if(retstate == OK)
    {
        OFFSCREEN_POSITION *pos = APIMalloc(sizeof(OFFSCREEN_POSITION));
        if(pos == NULL)
        {
            /* If we're this low on memory, we can't keep track of the allocation
               order.  When the time comes to release the position, it won't be in
               the list, and so the release will only succeed if it's done in the
               reverse order of allocation. */

            /* TBD: raise warning */
         SCRNMAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SMGetFreeOffscreenPosition", "Offscr APIMalloc failed"));
        }else{
            pos->x      = *x;
            pos->y      = *y;
            pos->width  = width;
            pos->height = height;
            pos->free   = FALSE;
            pos->next   = area_info.ai_offscreen_info.positions;
            area_info.ai_offscreen_info.positions = pos;
        }
        SMSetAreaInfo(offscreen_area, AI_OFFSCREEN_INFO, &area_info.ai_offscreen_info);
    }

    return (retstate);
}


/*******************************************************************************
 *
 *  Function Name :  SMReleaseOffscreenPosition
 *  Description   :  This will only release the position immediately if it is the last position
 *                   that was allocated; otherwise the release will be postponed until
 *                   subsequently-allocated positions have all been freed
 *  Parameters    :  offscreen_area - tag of an existing offscreen area
 *                   width  - width of previously allocated offscreen area
 *                   height - height of previously allocated offscreen area
 *                   x,y - allocated free position on offscreen area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS SMReleaseOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT x, USHORT y)
{
    STATUS retstate = OK; /* return value of the function */

    OFFSCREEN_POSITION *pos;
    AREA_INFO area_info;
    BOOLEAN changed = FALSE; /* set when area_info has been changed */
    SMGetAreaInfo(offscreen_area, AI_ALL_FIELDS, &area_info);

    /* look for this position in the linked list, and free it if it's there */
    for(pos=area_info.ai_offscreen_info.positions; pos; pos=pos->next)
    {
        if(pos->x      == x      &&
           pos->y      == y      &&
           pos->width  == width  &&
           pos->height == height &&
           !pos->free)
        {
            pos->free = TRUE;
            break;
        }
    }
    if(pos)
    {
        /* Position was in the list, and has now been freed.  We should now permanently
           remove all free items from the top of the list (including this one, if it
           happened to be at the top). */

        while(area_info.ai_offscreen_info.positions && area_info.ai_offscreen_info.positions->free)
        {
            OFFSCREEN_POSITION *next = area_info.ai_offscreen_info.positions->next;
            retstate = SMReleaseOffscreenPositionFromArea(&area_info,
                                                          area_info.ai_offscreen_info.positions->width,
                                                          area_info.ai_offscreen_info.positions->height,
                                                          area_info.ai_offscreen_info.positions->x,
                                                          area_info.ai_offscreen_info.positions->y);
            if (retstate == OK)
            {
                APIFree(area_info.ai_offscreen_info.positions);
                area_info.ai_offscreen_info.positions = next;
                changed = TRUE;
            }
            if(retstate != OK) break;
        }
    }else{
        /* Position was not in the list.  If it's because we failed to allocate memory
           when allocating the position, then we should attempt to free it anyway;
           if we're lucky, it'll succeed.  If it's because we've been given the wrong
           parameters, then it ought to fail anyway.  This isn't ideal, but it's no
           worse than not keeping track at all -- and if memory's that low, then this
           is likely to be a relatively minor problem. */
        retstate = SMReleaseOffscreenPositionFromArea(&area_info, width, height, x, y);
        /* CQ 1730765 : To remove PC Lint warning */
        if (retstate == OK)
        {
            changed = TRUE;
        }
    }

    if(changed) SMSetAreaInfo(offscreen_area, AI_OFFSCREEN_INFO, &area_info.ai_offscreen_info);

    return (retstate);
}


/*******************************************************************************
 *
 *  Function Name :  SMGetFreeOffscreenPositionFromArea
 *  Description   :
 *  Parameters    :  area_info - area_info for an existing offscreen area, as obtained
 *                               by SMGetAreaInfo(tag, AI_ALL_FIELDS, &area_info);
 *                   width  - width of required offscreen area
 *                   height - height of required offscreen area
 *                   x,y - allocated free position on offscreen area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful; caller should at some point write back changes with
 *                                          SMSetAreaInfo(tag, AI_OFFSCREEN_INFO, &area_info.ai_offscreen_info);
 *                      ERROR             - failure
 *
 ******************************************************************************/
static STATUS SMGetFreeOffscreenPositionFromArea(AREA_INFO *area_info, USHORT width, USHORT height, USHORT *x, USHORT *y)
{
    STATUS retstate = OK; /* return value of the function */

    /* ST 080801: CQ3653 */
    /* Keep the coords on an even boundary */
    if (width & 0x1)
    {
        width++;
    }
    if (height & 0x1)
    {
        height++;
    }

    /* Only valid for offscreen areas */
    if (area_info->ai_area_type != OFFSCREEN_AREA)
    {
        retstate = FAIL;
    }
    else
    {
        BOOLEAN bFoundPosition=FALSE;

        /* Check where the requested object can fit in the offscreen area */
        if ((area_info->ai_offscreen_info.x_start + width) <= (area_info->ai_area.x_start + area_info->ai_area.width))
        {
            /* it fits horizontally - check vertically */
            if ((area_info->ai_offscreen_info.y_start + height) <= (area_info->ai_area.y_start + area_info->ai_area.height))
            {
                /* it fits vertically as well - return this */
                *x=area_info->ai_offscreen_info.x_start;
                *y=area_info->ai_offscreen_info.y_start;
                bFoundPosition=TRUE;
            }
        }
        if (!bFoundPosition)
        {
            /* Try on the next available line */
            if ((area_info->ai_offscreen_info.y_next + height) < (area_info->ai_area.y_start + area_info->ai_area.height))
            {
                /* it fits vertically - check horizontally */
                if (width <= area_info->ai_area.width)
                {
                    /* it fits horizontally as well - return this */
                    *x=area_info->ai_area.x_start;
                    *y=area_info->ai_offscreen_info.y_next;
                    bFoundPosition=TRUE;
                }
            }
        }
        if (bFoundPosition)
        {
            if (*x < area_info->ai_offscreen_info.x_start)
            {
                area_info->ai_offscreen_info.y_start=area_info->ai_offscreen_info.y_next;
                area_info->ai_offscreen_info.x_start=(*x + width);
            }
            else
            {
                area_info->ai_offscreen_info.x_start+=width;
            }

            if (area_info->ai_offscreen_info.y_next < (area_info->ai_offscreen_info.y_start + height))
            {
                area_info->ai_offscreen_info.y_next = (area_info->ai_offscreen_info.y_start + height);
            }
        }
        else
        {
            retstate = FAIL;
        }
    }

    return(retstate);
}

/*******************************************************************************
 *
 *  Function Name :  SMReleaseOffscreenPositionFromArea
 *  Description   :  This will only release the position if it is the last position
 *                   that was allocated.
 *  Parameters    :  area_info - area_info for an existing offscreen area, as obtained
 *                               by SMGetAreaInfo(tag, AI_ALL_FIELDS, &area_info);
 *                   width  - width of previously allocated offscreen area
 *                   height - height of previously allocated offscreen area
 *                   x,y - allocated free position on offscreen area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful; caller should at some point write back changes with
 *                                          SMSetAreaInfo(tag, AI_OFFSCREEN_INFO, &area_info.ai_offscreen_info);
 *                      ERROR             - failure
 *
 ******************************************************************************/
static STATUS SMReleaseOffscreenPositionFromArea(AREA_INFO *area_info, USHORT width, USHORT height, USHORT x, USHORT y)
{
    STATUS retstate = OK; /* return value of the function */

    /* ST 080801: CQ3653 */
    /* Keep the coords on an even boundary */
    if (width & 0x1)
    {
        width++;
    }
    if (height & 0x1)
    {
        height++;
    }

    /* Only valid for offscreen areas */
    if (area_info->ai_area_type != OFFSCREEN_AREA)
    {
        retstate = FAIL;
    }
    else if (   (   (area_info->ai_offscreen_info.x_start == (USHORT)(x + width))
                    && (area_info->ai_offscreen_info.y_start == y))
             || (   (area_info->ai_offscreen_info.x_start == area_info->ai_area.x_start)
                    && (area_info->ai_offscreen_info.y_start >= (USHORT)(y+height)))
            )
    {
        /* This is the last offscreen position which was allocated, so we can free it */

        /* ST 090801: CQ3648 */
        /* As we are at the start of a horizontal block, we can free the screen block vertically */
        if(x == area_info->ai_area.x_start)
        {
            area_info->ai_offscreen_info.y_next = area_info->ai_offscreen_info.y_start;
        }

        area_info->ai_offscreen_info.x_start = x;
        area_info->ai_offscreen_info.y_start = y;
    }
    else
    {
        /* the area wasn't the last on the list, so we can't free it...*/
        retstate=FAIL;
    }

    return(retstate);
}

HDI_STATUS CORESetOSDFormats (OSD_FORMATS formats_supported)
{
    return (OK);
}





