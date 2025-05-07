/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    iEngine
*  Task/Module Name    :    Legacygraphics
*  File Name           :    scrnman.c
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    Core SCRNMAN emulation
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.20  $$Author:   janakiramr  $$Date:   Jul 12 2007 19:33:54  $
*
******************************************************************************/

#include <string.h>
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"
#include "apigui32.h"
#include "api_cmm.h"
#include "hdiosd.h"
#include "coretask.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "apievent.h"
#include "scrnman.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include "davincidebug.h"
#include "cdi.h"
#include "graphicsstub.h"
#include "davinciapi_type.h"
#include "plane.h"
#include "dal_plane.h"
#include "davinciapi_type.h"

/* Core used to do this, so we must do it too */
#define Y_OFFSET 2
#ifndef UNIT_TESTING
WINDOW_MANAGER_CLIENT_ID LGClientID;
#else
WINDOW_MANAGER_CLIENT_ID LGClientID = 1;
#endif
const OSDYUVCOLOUR *osd_palette;
uint32_t argb_palette[256];

static OS_EVENT *area_list_sem_id; /* holds the semaphore which allows the
                          * drawing routines to avoid area_list & area_tag conflicts
                          */
#ifdef	WIN32
	/* OSD Format configured through INI file */
	int g_OSDFORMAT;
#endif

/* Assuming that there is only one Offscreen area created by Application */
static TAG offscreen_area_tag = NULL;

/****** offscreen area manager ******/

#define AI_ALL_FIELDS  (0)
#define AI_OFFSCREEN_INFO   (20)

typedef struct OFFSCREEN_POSITION
{
    struct OFFSCREEN_POSITION *next; /* next in singly-linked list */
    USHORT x; /* dimensions of this position */
    USHORT y;
    USHORT width;
    USHORT height;
    BOOLEAN free; /* TRUE when position is freed, and waiting to be
                     removed from OSD */
} OFFSCREEN_POSITION;

typedef struct _offscreen_area_info
{
    USHORT x_start;
    USHORT y_start;
    USHORT y_next;
    OFFSCREEN_POSITION *positions; /* list of allocated positions */
} OFFSCREEN_INFO;

typedef UBYTE PRIORITY;
typedef struct area_info
{

 /*   TAG                 ai_hdi_tag;  */
    OSDAREA             ai_area;
    AREA_TYPE           ai_area_type;
    OFFSCREEN_INFO      ai_offscreen_info;
/*    OS_EVENT            *ai_qinfo; */
    enum AREA_STATUS    ai_status;
    BOOLEAN             ai_used;
/*    PRIORITY            ai_priority; */
/*    UBYTE               ai_task_id;  */
    struct area_info    *ai_next;
    struct area_info    *ai_prev;

}AREA_INFO;

typedef struct tag_AreaList
{
    LGDavinciArea *da_start;
    UBYTE fullscreen_running; /* For smart calculations */
    ULONG area_id_seed; /* Generates the unique area tag */
    ULONG areas_created_so_far; /* For debugging */
    ULONG areas_deleted_so_far; /* For debugging */
    ULONG number_of_existing_areas; /* For debugging */
}AreaList;

static AreaList area_list ; /* will be initialised in InitScreenManager */

static AREA_INFO offscreen_area_info = {{ 0, 0, 720, 476 }};

extern void set_fullscreen_status(uint8_t fullscreen_running);
extern STATUS LGClearArea(TAG area_tag, UBYTE bg_colour);
extern STATUS ClearArea(TAG area_tag, UBYTE bg_colour);

TAG GetCanvas(TAG area_tag);
TAG LGGetCanvas(TAG area_tag);
TAG GetAreaPointer(TAG area_tag);
TAG LGGetAreaPointer(TAG area_tag);
STATUS ResizeArea(TAG area_tag, USHORT x1, USHORT y1, USHORT  x2, USHORT y2);
STATUS LGResizeArea(TAG area_tag, USHORT x1, USHORT y1, USHORT  x2, USHORT y2);
STATUS ShowArea(TAG area_tag, BOOLEAN show);
STATUS LGShowArea(TAG area_tag, BOOLEAN show);
static void initAreas(void);
#ifdef CDI_IMPLEMENTATION
static STATUS createOSDPlanes( const OSDAREA *area, LG_AREA_TYPE area_type, void **planeID);
#endif

void LGFullScreenOSDRunning(uint8_t fullscreen)
{

    set_fullscreen_status( fullscreen);
    /* Can be notified even to subtitles here*/
}
#ifndef UNIT_TESTING


STATUS SMSendMessage(TAG area_tag)
{
    /* Not required for Fingerprint,
       Will be removed if subtitles doesn't require.
       Depends on the subtitles implementation */
    return (OK);
}
static STATUS new_area(hDavinciCanvas canvas, int32_t x, int32_t y,
                       int32_t w, int32_t h, TAG *tag, LG_AREA_TYPE area_type, void *planeID )
{

    LGDavinciArea *da = APIPseudoMalloc(sizeof(*da));
    if(da == NULL)
    {
        DBG((CVR_ERR, MOD_LGC, "\n new_area :::::::: Out of Memory\n"));
        return OUT_OF_MEM;
    }
    da->canvas = canvas;
    da->x = x;
    da->y = y;
    da->w = w;
    da->h = h;


    da->task_id = OSGetTaskID();
    da->fullscreen = FALSE;

    /* Check whether the area is fullscreen */
    if(da->task_id == APP_PRIORITY && (area_type != AREA_TYPE_OFFSCREEN))
    {
   /* Remove 4 etc., the magic numbers,  Use macro instead */
        if( (da->x <= 4) && (da->y <= 4) && (da->w >= offscreen_area_info.ai_area.width - 4) && (da->h >= offscreen_area_info.ai_area.height-4))
        { /* Any screen that satisfies this condition is treated as a fullscreen */
            da->fullscreen = TRUE;
        }
    }
    AreaListWaitOnSemaphore();
    area_list.number_of_existing_areas++;
    area_list.areas_created_so_far ++;
    da->area_id = area_list.area_id_seed++;

    /* Add the new area to the list */
    da->next = area_list.da_start;
    area_list.da_start = da;
    da->lg_area_type = area_type;
    da->mem_canvas = NULL;

    if(area_type == AREA_TYPE_OSD1 && da->task_id == APP_PRIORITY && da->fullscreen )/* osd-screen */
    {
        area_list.fullscreen_running ++;
        LGFullScreenOSDRunning(1);
    }

    *tag = (void *)(da->area_id); /* Unique area_id is returned */
    da->hidden = FALSE;
    da->planeID = planeID;
    if(area_type == AREA_TYPE_OSD1)
    {
        ShowArea((TAG)da->area_id, FALSE); /* Hide the area */
    }
    AreaListReleaseSemaphore();
   return OK;


}


/****** screen manager ******/
static void initAreas(void)
{
    AreaListWaitOnSemaphore();
    area_list.da_start = NULL;
    area_list.number_of_existing_areas = 0;
    area_list.fullscreen_running = 0;
    area_list.areas_created_so_far = 0;
    area_list.areas_deleted_so_far = 0;
    area_list.area_id_seed = 2;
    AreaListReleaseSemaphore();
}
#if defined(WIN32)
extern HDI_STATUS CORESetOSDFormats(OSD_FORMATS formats);
#endif

STATUS InitScreenManager(void)
{
DAVINCI_DECL;
DBG((CVR_API, MOD_LGC, "InitScreenManager"));
#if defined(WIN32)
	/* Function called by the driver in STB;
	simulating the same for MHDK		*/
	CORESetOSDFormats(g_OSDFORMAT);
#endif
DAVINCI(daVinci3_ConnectApplication(&LGClientID));
    /*
    DAVINCI(daVinci3_ControlFeatures(LGClientID,
                                DAVINCI_FEATURE_LEGACY_PNG_TRANSPARENCY |
                                DAVINCI_FEATURE_LEGACY_COLOR_MATCHING));
    */

    /* DV3 is started in Normal mode.
       HTMLEngine may set a different control features during its existence.
     */
    DAVINCI(daVinci3_ControlFeatures(LGClientID, 0));

    DAVINCI(daVinci3_GetExclusiveMode(LGClientID));

    initAreas(); /* Initialised legacy area support */

    DBG((CVR_API, MOD_LGC, "InitScreenManager - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIConfigureGraphics(ULONG featureMask)
{
    DAVINCI_DECL;
    DAVINCI(daVinci3_ControlFeatures(LGClientID, featureMask));
    return CORE_STATUS;
}

BOOLEAN LGValidAreaTag(TAG area_tag)
{
    LGDavinciArea *da;
    BOOLEAN retVal = FALSE;
    da = area_list.da_start;

    while(da != NULL)
    {
        if( (TAG)da->area_id == area_tag)
            retVal =  TRUE;
        da = da->next;
    }
    return retVal;
}

TAG GetCanvas(TAG area_tag)
{
    LGDavinciArea *da;
    hDavinciCanvas canvas;
    da = area_list.da_start;
    canvas = NULL;
    if( area_tag > (TAG)1)
    {
        while(da != NULL)
        {
            if( (TAG) da->area_id == area_tag)
                break;
            da = da->next;
        }
    }
    else{
        da = NULL; /* NULL is returned if not found */
    }
    if(da!= NULL) /* Valid area is found */
    {
        if(da->hidden == TRUE)
            canvas = da->mem_canvas;
        else
            canvas = da->canvas;
    }
    return canvas;
}

TAG LGGetCanvas(TAG area_tag)
{
    hDavinciCanvas canvas;
    AreaListWaitOnSemaphore();
    canvas = GetCanvas(area_tag);
    AreaListReleaseSemaphore();
    return canvas;
}

TAG GetAreaPointer(TAG area_tag)
{
    LGDavinciArea *da;
    da = area_list.da_start;
    if(area_tag > (TAG) 0)
    {
        while(da != NULL)
        {
            if( (TAG)da->area_id == area_tag)
                break;
            da = da->next;
        }
    }
    else{
        da = NULL; /* NULL is returned if not found */
    }

    return da;
}

TAG LGGetAreaPointer(TAG area_tag)
{
    LGDavinciArea *da;
    AreaListWaitOnSemaphore();
    da = GetAreaPointer(area_tag);
    AreaListReleaseSemaphore();
    return da;
}

/* Use getRectIntersect from DV3 - Nalini*/
BOOLEAN LGDoAreasOverlap(TAG area_tag,OSDAREA *epg_area)
{
    LGDavinciArea *da;
        uint32_t x1, y1, x2, y2,x3,y3,x4,y4;
    da = (LGDavinciArea *)LGGetAreaPointer(area_tag);

    if(da == NULL || epg_area == NULL)
    {
        /* Something wrong. TODO: Print an CRITICAL ERROR */
        return FALSE;
    }
    x1 = epg_area->x_start;
    y1 = epg_area->y_start;
    x2 = epg_area->width +x1 -1;
    y2 = epg_area->height+y1 -1;
    x3 = da->x;
    y3 = da->y;
    x4 = da->x + da->w -1;
    y4 = da->y + da->h -1;


    if((((x1<=x3)&&(x3<=x2)) || ((x1<=x4)&&(x4<=x2)) || ((x3<=x1)&&(x1<=x4)) || ((x3<=x2)&&(x2<=x4)))
     &&
     (((y1<=y3)&&(y3<=y2)) || ((y1<=y4)&&(y4<=y2)) || ((y3<=y1)&&(y1<=y4)) || ((y3<=y2)&&(y2<=y4)))
    )
    {
        return TRUE;
    }
    else
    { /* Conflict found */
        return FALSE;
    }
}


#if 0
STATUS DeleteConflictedAreas(const OSDAREA *new_area, LG_AREA_TYPE requested_area_type)
{
    LGDavinciArea *da, *next;
    AREA_PRIORITY  curr_priority;
    USHORT taks_id;
    DAVINCI_DECL;
    taks_id = OSGetTaskID();
    if( requested_area_type == AREA_TYPE_DYNAMIC_MEMORY || requested_area_type == OFFSCREEN_AREA )
        return OK; /*rjr: Not handling conflicts in OFFSCREEN as of now */
    switch(taks_id)
    {
        case SUB_PRIORITY:
            return OK;
            /* curr_priority = AREA_PRIORITY_SUBTITLE; */
            break;
        case APP_PRIORITY:
            if(new_area->y_start < 4 && new_area->x_start <4 && new_area->height >476 && new_area->width >716)
                curr_priority = AREA_PRIORITY_FULLSCREEN; /* Fullscreen OSD */
            else
                curr_priority = AREA_PRIORITY_APPLICATION;
            break;
        default:
            return OK;
            /* curr_priority = AREA_PRIORITY_FINGERPRINT; */
    }

    da = area_list.da_start;
    while(area_list.number_of_existing_areas >0 && da!= NULL)
    {
        if(da != NULL)
        {
            next = da->next;
            if(LGDoAreasOverlap((TAG)da->area_id, new_area))
            {/* Delete The area */

                if(da->area_priority > curr_priority)
                {
                    return ERROR;
                }
                else
                {
                    core_status = SMSendMessage((TAG) da);
                    if(core_status == OK)
                    {
                        /*  LGClearArea((TAG)da); */
                        LGFullScreenOSDRunning(0);
                        FreeOSDAreaXt((TAG)da->area_id);
                    }
                    else
                    {
                        return ERROR;
                    }

                }
            }
            da= next;
        }
    }
    return OK;
}
#endif

STATUS LGRequestOSDArea(const OSDAREA *area, TAG *area_tag, LG_AREA_TYPE area_type, uint8_t *name)
{
    hDavinciCanvas canvas = NULL;
    UBYTE task_id = 0;
    DAVINCI_DECL;
    void *planeID = NULL;
    DAVINCI_CHECK_POINTER(area);
    DAVINCI_CHECK_POINTER(area_tag);
    task_id = OSGetTaskID();
    if(task_id== APP_PRIORITY && area_list.fullscreen_running && area_type == AREA_TYPE_OSD1)
    {
        return ERROR;  /*Not required as long as EPG takes care of it's own area */
    }
    if (area_type == AREA_TYPE_DYNAMIC_SURFACE)
    {
       DBG((CVR_MJR, MOD_LGC, "LGRequestOSDArea(AREA_TYPE_DYNAMIC_SURFACE, %s, xywh: %d, %d, %d, %d)\n",name, area->x_start, area->y_start  ,  area->width, area->height));
       DAVINCI(daVinci3_CreateCanvas(LGClientID, (char *)name,
                             area->x_start, area->y_start  ,/*do not do +y_offset here*/
                             area->width, area->height /* - Y_OFFSET */, &canvas));
       DAVINCI_IF
        {
            osd_palette = area->palette;
            davinci_rc = new_area(canvas, area->x_start, area->y_start , area->width,
                         area->height, area_tag, AREA_TYPE_DYNAMIC_SURFACE, planeID);
        }
    }

    /* DAVINCI(DeleteConflictedAreas(area, area_type));   Not needed as of now, as 1. application takes care of this 2. Overlapping areas can now be created */
    if(area_type == AREA_TYPE_OSD1)
    {
#ifdef CDI_IMPLEMENTATION   /* Create onscreen as a plane in CDI */
        DAVINCI(createOSDPlanes(area, area_type, &planeID));
        DAVINCI(daVinci3_CreateCanvas(LGClientID, "VISIBLE_SCREEN",
                            0, 0 , area->width, area->height, &canvas)); /* x_start & y_start taken care at plane creation */
#else 
        DAVINCI(daVinci3_CreateCanvas(LGClientID, "OSD1",
                             area->x_start, area->y_start  ,
                             area->width, area->height /* - Y_OFFSET */, &canvas));
#endif
        DAVINCI_IF
        {
            osd_palette = area->palette;
            davinci_rc = new_area(canvas, area->x_start, area->y_start , area->width,
                         area->height, area_tag, AREA_TYPE_OSD1, planeID);
        }
    }
    else if(area_type == AREA_TYPE_DYNAMIC_MEMORY)
    {  /* For fingerprinting & may be for subtitles also */
        DAVINCI(daVinci3_CreateCanvas(LGClientID, "DYNAMIC_MEMORY",
                             area->x_start, area->y_start  ,
                             area->width, area->height, &canvas));

        DAVINCI_IF
        {
            davinci_rc = new_area(canvas, area->x_start, area->y_start  , area->width,
                         area->height, area_tag, AREA_TYPE_DYNAMIC_MEMORY, planeID);
        }
    }
    else if (area_type == AREA_TYPE_OFFSCREEN)
    {  /* For fingerprinting */
#ifdef CDI_IMPLEMENTATION   /* Create offscreen as a plane in CDI */
      DAVINCI(createOSDPlanes(area, area_type, &planeID));
       DAVINCI(daVinci3_CreateCanvas(LGClientID, "OFF_SCREEN",
                            0, 0, area->width, area->height, &canvas));/* x_start & y_start taken care at plane creation */
#else
        DAVINCI(daVinci3_CreateCanvas(LGClientID, "OSD1_OFFSCREEN",
                             area->x_start, area->y_start ,
                             area->width, area->height /* -Y_OFFSET */,
                             &canvas));
#endif                            
        DAVINCI_IF
        {
            davinci_rc = new_area(canvas, area->x_start, area->y_start, area->width,
                         area->height /*-Y_OFFSET */, area_tag, AREA_TYPE_OFFSCREEN, planeID);
            DBG((CVR_MJR, MOD_LGC, "created OSD1_OFFSCREEN area %p", *area_tag));
        }
    }
    if(davinci_rc != ERR_DAVINCI_OK)
    {
        core_status = FAIL;
        DBG((CVR_FTL, MOD_LGC, "LGRequestOSDArea Failed : OSD1 area  Areas Created %d, Deleted %d, Existing %d ",area_list.areas_created_so_far,area_list.areas_deleted_so_far,area_list.number_of_existing_areas));
    }
    else
    {
        core_status = OK;
        DBG((CVR_MJR, MOD_LGC, "created  area, ID: %d,  type: %d", area_list.da_start->area_id, area_list.da_start->lg_area_type));
    }

    return CORE_STATUS;
}


/* This function is called by Subtitling & Fingerprinting modules */
STATUS RequestOSDAreaXt(const OSDAREA *area, TAG *area_tag, LG_AREA_TYPE lg_area_type)
{
    return  LGRequestOSDArea( area, area_tag, lg_area_type, NULL);
}

/* To support legacy Engines which know only legacy HDI Areas
    NOT TO BE USED BY NEW COMPONENTS LIKE, FLASH/NETFRONT/WEBKIT

    NOTE: Make sure that this area is released before the plane is destroyed
*/
STATUS APIRequestPlaneArea(const OSDAREA *area, TAG *area_tag, void *planeID)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciPlaneParams outPlaneParams = {NULL};
    STATUS status = ERROR;
    DBG((CVR_API, MOD_LGC, ">>APIRequestPlaneArea\n"));
    rc = daVinci3_GetPlaneParameters(LGClientID, planeID, &outPlaneParams);
    if (rc == ERR_DAVINCI_OK)
    {
        status = LGRequestOSDArea(area, area_tag, AREA_TYPE_DYNAMIC_SURFACE, (uint8_t *)outPlaneParams.name);
    }

    DBG((CVR_API, MOD_LGC, "<<APIRequestPlaneArea: status:%d\n", status));
    return status;
}

STATUS RequestOSDArea(const OSDAREA *area, TAG *area_tag)
{
/* Dont allow subtitle task to creata an area on OSD */
/* return  LGRequestOSDArea( area, area_tag, OSD_AREA);  */
	*area_tag = NULL; /* Set area_tag to null, as Core is yet (Feb 2008) not allowed to display subtitles in DV3 Platform */
    return ERROR;
}

STATUS APIRequestOSDArea(const OSDAREA *area, TAG *area_tag)
{
    return LGRequestOSDArea( area, area_tag, AREA_TYPE_OSD1, NULL);
}

STATUS APIGetAreaPos(TAG area_tag, USHORT *x_start, USHORT *y_start, USHORT *width, USHORT *height)
{
    LGDavinciArea *da = (LGDavinciArea *)LGGetAreaPointer(area_tag);
    DAVINCI_DECL;

    if (da == NULL)
    {
        DBG((CVR_ERR, MOD_LGC, "APIGetAreaPos - status:0x%0X", ERROR));
        return ERROR;
    }

    DAVINCI_IF
    {
        *width = (SHORT) da->w;
        *height = (SHORT) da->h;
        *x_start = (SHORT) da->x;
        *y_start = (SHORT) da->y;
    }
    return CORE_STATUS;
}

extern STATUS ClearAreaTrueColour(TAG area_tag, ULONG bg_colour);

/* Protect the caller with AreaListSemaphore */
STATUS ShowArea(TAG area_tag, BOOLEAN show)
{

    LGDavinciArea *da = NULL;
    DAVINCI_DECL;

    da = (LGDavinciArea *)(GetAreaPointer(area_tag));
    if( da == NULL || da->lg_area_type != AREA_TYPE_OSD1)
        return ILLEGAL_AREA_TAG;
    /* Show the OSD area */
    if(show == TRUE && da->hidden==TRUE)
    {
#ifdef CDI_IMPLEMENTATION
        daVinci3_SetVisibility(LGClientID, da->planeID, TRUE);
#else    
        if( da->mem_canvas != NULL)
        {
            DAVINCI(daVinci3_Blit(LGClientID, da->canvas, 0, 0,  da->w-1, da->h-1, da->mem_canvas, 0, 0, da->w-1, da->h-1, 0, BLITMODE_NO_TRANSPARENT));
            DAVINCI(daVinci3_DestroyCanvas(LGClientID, &da->mem_canvas));
            da->mem_canvas = NULL;
        }
#endif                
        da->hidden = FALSE;

    }
    /* Hide Area */
    else if(show == FALSE && da->hidden== FALSE)
    {
#ifdef CDI_IMPLEMENTATION
        daVinci3_SetVisibility(LGClientID, da->planeID, FALSE);
#else      
        DAVINCI(daVinci3_CreateCanvas(LGClientID, "DYNAMIC_MEMORY", 0, 0,  da->w, da->h, & da->mem_canvas));
        DAVINCI(daVinci3_Blit(LGClientID, da->mem_canvas, 0, 0, da->w-1, da->h-1,  da->canvas, 0,  0,  da->w-1,  da->h-1, 0, BLITMODE_NO_TRANSPARENT));
        ClearAreaTrueColour(area_tag,0x0000ab00);
#endif
        da->hidden = TRUE;
    }
    return CORE_STATUS;
}

STATUS LGShowArea(TAG area_tag, BOOLEAN show)
{
    STATUS status= OK;
    AreaListWaitOnSemaphore();
    status = ShowArea(area_tag, show);
    AreaListReleaseSemaphore();
    return status;
}


BOOLEAN DeleteFromAreaList(TAG area_tag)
{
    LGDavinciArea *da_temp,*da,*da_deleted = NULL;
    LGDavinciArea *da_in;
    da_in = da = (LGDavinciArea *)(GetAreaPointer(area_tag));
    da_temp = area_list.da_start;

    if((da_temp != NULL) && (area_tag == (TAG)da_temp->area_id)) /* Match found at first entry */
    {
        /* Delete the first area-element in the area_list*/
        da_deleted = da_temp;
        area_list.da_start = area_list.da_start->next;
        /* will be freed by the caller */

        area_list.areas_deleted_so_far++;
        area_list.number_of_existing_areas--;
        if(da_deleted->fullscreen && (da_deleted->lg_area_type == AREA_TYPE_OSD1) && (da_deleted->task_id == APP_PRIORITY ))
        {
            area_list.fullscreen_running --;
        }
        return TRUE;
    }
    else /* Area found in the middle or at the end of the list*/
    {
        while(NULL != da_temp )
        {
            if ((da_temp->next != NULL) && (area_tag == (TAG)da_temp->next->area_id))
            {
                da_deleted = da_temp->next;
                break;
            }
            da_temp = da_temp->next;
        }
    }

    if((da_temp != NULL) && (NULL == da_temp->next))
    {  /* area not found */
        return FALSE;
    }
    else/* area_tag found */
    {

        if( (da_temp != NULL) && (da_temp->next != NULL) )
        {
            da_temp->next = da_temp->next->next;
            /* Update the list */
            area_list.areas_deleted_so_far++;
            area_list.number_of_existing_areas--;
            if(da_deleted->fullscreen && (da_deleted->lg_area_type == AREA_TYPE_OSD1) && (da_deleted->task_id == APP_PRIORITY ))
            {
                area_list.fullscreen_running --;
            }
            return TRUE;
        }
    }
   return FALSE;
}

#if 0
STATUS LGFreeAreaTag(TAG tag)
{
    LGDavinciArea *da = NULL;
    UBYTE task_id = 0;
    DAVINCI_DECL;
    da = (LGDavinciArea *)LGGetAreaPointer(tag);
    DAVINCI_CHECK_POINTER(da);
    if(davinci_rc != OK)
    {
        core_status = ILLEGAL_AREA_TAG;
    }
    DAVINCI_IF
    {
        task_id = OSGetTaskID();
        if(da->task_id != task_id)
        {
            /* Other task is trying to delete the area */
            core_status = ERROR;
        }
    }
    DAVINCI_IF
    {
        LGClearArea(tag, 0x00);

        if(da->fullscreen)
            LGFullScreenOSDRunning(0);
        LGDeleteFromAreaList(tag);

        APIPseudoFree(da);
    }
    return CORE_STATUS;
}

#endif


STATUS FreeOSDAreaXt(TAG area_tag)
{
    LGDavinciArea *da = NULL;
    UBYTE task_id = 0;
    DAVINCI_DECL;

    da = (LGDavinciArea *)GetAreaPointer(area_tag);
    DAVINCI_CHECK_POINTER(da);
    if(davinci_rc != OK)
    {
        core_status = ILLEGAL_AREA_TAG;
    }
    DAVINCI_IF
    {
        task_id = OSGetTaskID();
        if(da->task_id != task_id)
        {
            /* Other task is trying to delete the area */
            core_status = ERROR;
        }
        if(da->lg_area_type == AREA_TYPE_OFFSCREEN)
            offscreen_area_tag = NULL;
    }
    DAVINCI_IF
    {

        /* Notify fingerprint, subtitles etc of the fullscreen osd status*/
        if(da->fullscreen)
            LGFullScreenOSDRunning(0);

        /* Destroy OSD Canvas */
        daVinci3_DestroyCanvas(LGClientID, &da->canvas);

        /* Destroy Memory Canvas if any */
        if(da->mem_canvas != NULL)
            daVinci3_DestroyCanvas(LGClientID, &da->mem_canvas);
#ifdef CDI_IMPLEMENTATION
        if(da->planeID != NULL)
        {
            DBG((CVR_MJR, MOD_LGC, "%d planeID is destroyed \n",da->planeID));
            daVinci3_DestroyPlane(LGClientID, da->planeID);
        }
#endif
        DeleteFromAreaList(area_tag);


        APIPseudoFree(da);
    }
    return CORE_STATUS;
}

/* Protected by Sem */
STATUS FreeOSDArea(TAG area_tag)
{
    STATUS  retstate=OK;
    AreaListWaitOnSemaphore();
    retstate = FreeOSDAreaXt(area_tag);
    AreaListReleaseSemaphore();
    return retstate;
}


STATUS APIFreeOSDArea(TAG area_tag)
{

    LGDavinciArea *da = NULL;
    DAVINCI_DECL;

    da = (LGDavinciArea *)GetAreaPointer(area_tag);
    DAVINCI_CHECK_POINTER(da);
    if(davinci_rc != OK)
    {
        core_status = ILLEGAL_AREA_TAG;
        return OK;
    }
    return FreeOSDArea(area_tag);
}

STATUS FreeAllOSDAreas()
{
    STATUS status = OK;
    TAG area_tag_temp;
    LGDavinciArea *da = (LGDavinciArea *)area_list.da_start;

    while(da != NULL)
    {
        area_tag_temp = da->next;
        if(!isGraphicObjectArea( da ))
        {
            if(FreeOSDAreaXt((TAG) da->area_id)!= OK)
                status = NOT_OK	;
        }
        da = area_tag_temp;
    }

    return status;
}

STATUS LGFreeAllOSDAreas()
{
    STATUS status = OK;
    AreaListWaitOnSemaphore();
    status = FreeAllOSDAreas();
    AreaListReleaseSemaphore();
    return status;
}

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

 /*rjr : incomplete & not required */

STATUS APIMoveOSDArea(TAG area_tag, USHORT new_x, USHORT new_y)
{

    return FEATURE_NOT_SUPPORTED;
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

/* A new field    "AREA_STATUS ai_status" has been added to  struct AREA_INFO
*/
/* rjr: Assuming the TAG    area_info_tag passed is an AREA_INFO tag...
   This function is not at all referenced by SkyLife C- EPG */
   /* This function is not used by SkyLife EPG */
STATUS APIGetAreaStatus(TAG area_info_tag, enum AREA_STATUS *area_status)
{


    AREA_INFO *ai = area_info_tag;
    DAVINCI_DECL;
    /* SMWaitOnSemaphore(); */
    DAVINCI_CHECK_AREA_TAG(area_info_tag);
    DAVINCI_CHECK_POINTER(area_status);
    DAVINCI_IF
    {
        *area_status = ai->ai_status;
    }
    /* SMReleaseSemaphore(); */
    return (CORE_STATUS);
}
/* Assuming that there is only one Offscreen area created by Application */
/* static TAG offscreen_area_tag = NULL; decleared at top of this file */

TAG LGGetOffScreenAreaTag()
{
    return offscreen_area_tag;
}
STATUS APIRequestOffscreenArea(const OSDAREA *area, TAG *area_tag)
{
    /* Centralised semaphore protected area handling */
    STATUS s = LGRequestOSDArea(area, area_tag, AREA_TYPE_OFFSCREEN, NULL);
    offscreen_area_tag = *area_tag;
    return s;
}

HDI_STATUS OSD_HDIOSDDisplay(BOOLEAN enable)
{
    int32_t err1, err2;

    err1 = daVinci3_EnableOSD(LGClientID, 0, enable);
    err2 = daVinci3_EnableOSD(LGClientID, 1, enable);

    return (err1 == ERR_DAVINCI_OK && err2 == ERR_DAVINCI_OK)? OK: ERROR;
}

static STATUS SMGetOffScreenAreaInfo(TAG tag, USHORT field, void *data)
{
    if( field !=AI_ALL_FIELDS)
    {
        /* AI_ALL_FIELDS is the only field that is in use & so is supported */
        return ERROR;
    }
    {
    memcpy(data, &offscreen_area_info, sizeof(offscreen_area_info));
	}
    return OK;
}

static STATUS SMSetOffSCreenAreaInfo(TAG tag, USHORT field, void *data)
{
    if(field != AI_OFFSCREEN_INFO)
    {
        /* AI_OFFSCREEN_INFO is the only field that is in use & so is supported */
        return ERROR;
    }
	{
    memcpy(&offscreen_area_info.ai_offscreen_info, data,
               sizeof(offscreen_area_info.ai_offscreen_info));
	}
    return OK;
}

/*******************************************************************************
 *
 *  Function Name :  SMGetFreeOffscreenPositionFromArea
 *  Description   :
 *  Parameters    :  area_info - area_info for an existing offscreen area, as
 *                   obtained by SMGetOffScreenAreaInfo(tag, AI_ALL_FIELDS, &area_info);
 *                   width  - width of required offscreen area
 *                   height - height of required offscreen area
 *                   x,y - allocated free position on offscreen area
 *  Changes       :
 *  Returns       :  status
 *                   OK    - successful; caller should at some point write
 *                           back changes with
 *                           SMSetOffSCreenAreaInfo(tag, AI_OFFSCREEN_INFO,
 *                                         &area_info.ai_offscreen_info);
 *                   ERROR - failure
 *
 ******************************************************************************/
static STATUS SMGetFreeOffscreenPositionFromArea(AREA_INFO *area_info,
                                                 USHORT width, USHORT height,
                                                 USHORT *x, USHORT *y)
{
    STATUS retstate = OK; /* return value of the function */
    BOOLEAN bFoundPosition=FALSE;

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

    /* Check where the requested object can fit in the offscreen area */
    if ((area_info->ai_offscreen_info.x_start + width) <=
        (area_info->ai_area.x_start + area_info->ai_area.width))
    {
        /* it fits horizontally - check vertically */
        if ((area_info->ai_offscreen_info.y_start + height) <=
            (area_info->ai_area.y_start + area_info->ai_area.height))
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
        if ((area_info->ai_offscreen_info.y_next + height) <
            (area_info->ai_area.y_start + area_info->ai_area.height))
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
            area_info->ai_offscreen_info.y_start =
                area_info->ai_offscreen_info.y_next;
            area_info->ai_offscreen_info.x_start = (*x + width);
        }
        else
        {
            area_info->ai_offscreen_info.x_start+=width;
        }

        if (area_info->ai_offscreen_info.y_next <
            (area_info->ai_offscreen_info.y_start + height))
        {
            area_info->ai_offscreen_info.y_next =
                (area_info->ai_offscreen_info.y_start + height);
        }
    }
    else
    {
        retstate = FAIL;
    }

    return(retstate);
}

/*******************************************************************************
 *
 *  Function Name :  SMReleaseOffscreenPositionFromArea
 *  Description   :  This will only release the position if it is the last position
 *					 that was allocated.
 *  Parameters    :  area_info - area_info for an existing offscreen area, as obtained
 *                               by SMGetOffScreenAreaInfo(tag, AI_ALL_FIELDS, &area_info);
 *                   width  - width of previously allocated offscreen area
 *                   height - height of previously allocated offscreen area
 *                   x,y - allocated free position on offscreen area
 *  Changes       :
 *  Returns       :  status
 *                      OK    - successful; caller should at some point write back changes with
 *                              SMSetOffSCreenAreaInfo(tag, AI_OFFSCREEN_INFO, &area_info.ai_offscreen_info);
 *                      ERROR - failure
 *
 ******************************************************************************/
static STATUS SMReleaseOffscreenPositionFromArea(AREA_INFO *area_info,
                                                 USHORT width, USHORT height,
                                                 USHORT x, USHORT y)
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

    if (((area_info->ai_offscreen_info.x_start == (USHORT)(x + width)) &&
         (area_info->ai_offscreen_info.y_start == y)) ||
        ((area_info->ai_offscreen_info.x_start == area_info->ai_area.x_start) &&
         (area_info->ai_offscreen_info.y_start >= (USHORT)(y+height))))
    {
        /* This is the last offscreen position which was allocated, so
           we can free it */

		/* ST 090801: CQ3648 */
		/* As we are at the start of a horizontal block, we can free
         * the screen block vertically */
        if(x == area_info->ai_area.x_start)
        {
            area_info->ai_offscreen_info.y_next =
                area_info->ai_offscreen_info.y_start;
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

/*******************************************************************************
 *
 *  Function Name :  SMGetAreaRowHeight
 *  Description   :  An offscreen "row" can contain images of various heights
 *                   the height of the row is counted as the highest object,
 *                   so this function looks through all objects on the same
 *                   row, and finds the tallest.
 *  Parameters    :  area_info  - offscreen area info
 *                   y          - the row to search
 *  Changes       :  *height    - the height of the tallest object
 *  Returns       :  status
 *                      OK                - successful
 *
 ******************************************************************************/
static STATUS SMGetAreaRowHeight(AREA_INFO *area_info, USHORT y, USHORT *height)
{
    STATUS              status = OK;
    OFFSCREEN_POSITION  *pos = NULL;

    *height = 0;

    for(pos=area_info->ai_offscreen_info.positions; pos != NULL; pos=pos->next)
    {
        if (pos->y == y)
        {
            if (pos->height >= *height)
            {
                *height = pos->height;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name :  SMUseFreedButUnreleasedOffscreen
 *  Description   :  When deallocating offscreen area, objects are removed in
 *                   a last in first out order, so if you dont remove objects in
 *                   the wrong order, then you can leave large gaps in the
 *                   offscreen area. So you have huge gaps, but cant reuse them,
 *                   until the objects afterwards has been removed.
 *                   This function looks through the gaps, and tried to place
 *                   objects in the gaps.
 *  Parameters    :  width  - width of previously allocated offscreen area
 *                   height - height of previously allocated offscreen area
 *                   x,y - allocated free position on offscreen area
 *  Changes       :
 *  Returns       :  status
 *                      OK                - successful
 *                      ERROR             - failure
 *
 ******************************************************************************/
static STATUS SMUseFreedButUnreleasedOffscreen(AREA_INFO *area_info,
                                               USHORT width, USHORT height,
                                               USHORT *x, USHORT *y)
{
    STATUS              status = ERROR;
    OFFSCREEN_POSITION  *pos = NULL;
    OFFSCREEN_POSITION  *nearest_pos = NULL;
    USHORT              row_height = 0;
    USHORT              nearest_row_height = 0;

    for(pos=area_info->ai_offscreen_info.positions; pos != NULL; pos=pos->next)
    {
        if (pos->free)
        {
            SMGetAreaRowHeight(area_info, pos->y, &row_height);

            if ((pos->width >= width) && (row_height >= height))
            {
                /* so we've found a gap big enough for our object,
                   lets see if its a there are any better matches */
                if (nearest_pos != NULL)
                {
                    if (nearest_pos->y == pos->y)
                    {
                        nearest_row_height = row_height;
                    }
                    else
                    {
                        SMGetAreaRowHeight(area_info, nearest_pos->y,
                                           &nearest_row_height);
                    }

                    if ((pos->width != nearest_pos->width) ||
                        (row_height != nearest_row_height))
                    {
                        if ((pos->width) == (nearest_pos->width))
                        {
                            /* if both gaps are the same width, get
                               the gap which is nearer on height */
                            if (row_height < nearest_row_height)
                            {
                                nearest_pos = pos;
                            }
                        }
                        else
                        {
                            /* find the object with the nearest width */
                            if ((pos->width - width) <
                                (nearest_pos->width - width))
                            {
                                nearest_pos = pos;
                            }
                        }
                    }
                }
                else
                {
                    nearest_pos = pos;
                }
            }
        }
    }

    if (nearest_pos != NULL)
    {
        /* so, we've looped through the free'd but unreleased objects,
           and found the nearest match */

        *x = nearest_pos->x;
        *y = nearest_pos->y;
        nearest_pos->free = FALSE;

        if (width < nearest_pos->width)
        {
            /* when adding images to the offscreen, they go left to
               right, then move onto the next row, work left to right,
               etc etc.

               So, lets image we've found a 10x10 gap, and we want to
               insert a 5x5 object into it. we effectively only need a
               5x10 gap (because rows are always allocated by the
               height of the highest object), we cant do anything
               about the height gap, but we can do something about the
               width gap. So, insert an entry into the linked list,
               for the spare 5x10 gap */

            OFFSCREEN_POSITION *new_pos = daVinciHEAP_allocate(sizeof(OFFSCREEN_POSITION),DAVINCI_HEAP_USER_LEGACY);
            if(new_pos != NULL)
            {
                new_pos->free = FALSE;
                new_pos->x = nearest_pos->x;
                new_pos->y = nearest_pos->y;
                new_pos->height = height;
                new_pos->width = width;
                new_pos->next = nearest_pos->next;

                nearest_pos->free = TRUE;
                nearest_pos->x += width;
                nearest_pos->width -= width;
                nearest_pos->next = new_pos;
            }
        }

        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name :  SMCloseOffscreenGaps
 *  Description   :  Looks looks through  the offscreen area, for gaps, which
 *                   are next to eachother, and joins them, to make bigger gaps
 *                   available
 *  Parameters    :  area_info  - offscreen area info
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void SMCloseOffscreenGaps(AREA_INFO *area_info)
{
    OFFSCREEN_POSITION  *pos = NULL;
    OFFSCREEN_POSITION  *prev_pos = NULL;

    pos = area_info->ai_offscreen_info.positions;

    while(pos->next != NULL)
    {
        if ((prev_pos != NULL) && (pos->free == TRUE) &&
            (pos->y != prev_pos->y))
        {
            /* the linked list starts with the last image on the
            screen, and finishes with the first, so the first time we
            come across a new Y co-ordinate, will be the last entry on
            a horizontal row, so if we find a last entry on a row,
            thats free, then add any gap between the end of the
            object, and the width of the screen */

            if ((pos->x + pos->width) < area_info->ai_area.width)
            {
                pos->width += (area_info->ai_area.width -
                               (pos->x + pos->width));
            }
        }

        if (pos->free == TRUE)
        {
            if ((pos->next->free == TRUE) && (pos->y == pos->next->y) &&
                (pos->x == (pos->next->x + pos->next->width)))
            {
                /* current and next entries are free, both are on the
                   same y axis, and they are next to eachother, so
                   lets join them*/
                OFFSCREEN_POSITION *next_pos = NULL;

                next_pos = pos->next;
                pos->x = pos->next->x;

                pos->width += pos->next->width;
                if (pos->next->height > pos->height)
                {
                    pos->height = pos->next->height;
                }
                pos->next = pos->next->next;

                daVinciHEAP_free(next_pos);
            }
            else
            {
                prev_pos = pos;
                pos = pos->next;
            }
        }
        else
        {
            prev_pos = pos;
            pos = pos->next;
        }
    }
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
STATUS APIGetFreeOffscreenPosition(TAG offscreen_area, USHORT width,
                                   USHORT height, USHORT *x, USHORT *y)
{
    AREA_INFO area_info;
    DAVINCI_DECL;
    /* SMWaitOnSemaphore(); */
    if(offscreen_area == NULL)
    {
        /* SMReleaseSemaphore(); */
        return ILLEGAL_AREA_TAG;
    }
    SMGetOffScreenAreaInfo(offscreen_area, AI_ALL_FIELDS, &area_info);

    core_status = SMGetFreeOffscreenPositionFromArea(&area_info, width, height,
                                                  x, y);
    if(core_status == OK)
    {
        OFFSCREEN_POSITION *pos = daVinciHEAP_allocate(sizeof(OFFSCREEN_POSITION),DAVINCI_HEAP_USER_LEGACY);
        if(pos == NULL)
        {
            /* If we've run out of memory to keep track of
               allocations, then fail the entire request, as
               SMReleaseOffscreenPositionFromArea() wouldn't cope
               correctly with certain out-of-order releases.  Release
               the area immediately instead, to ensure the correct
               order. */
            SMReleaseOffscreenPositionFromArea(&area_info, width, height,
                                               *x, *y);
            core_status = FAIL;
        }else{
            pos->x      = *x;
            pos->y      = *y;
            pos->width  = width;
            pos->height = height;
            pos->free   = FALSE;
            pos->next   = area_info.ai_offscreen_info.positions;
            area_info.ai_offscreen_info.positions = pos;
        }
        SMSetOffSCreenAreaInfo(offscreen_area, AI_OFFSCREEN_INFO,
                      &area_info.ai_offscreen_info);
    }
    else
    {
        /* we cannot allocate space at the end of the offscreen stack,
           so lets look in the middle, for empty gaps that we can use */
        STATUS freed_status = ERROR;

        /* first make any gaps bigger if possible */
        SMCloseOffscreenGaps(&area_info);

        freed_status = SMUseFreedButUnreleasedOffscreen(&area_info, width,
                                                        height, x, y);

        if (freed_status != OK)
        {
            core_status = FAIL;
        }
        else
        {
            core_status = OK;
            SMSetOffSCreenAreaInfo(offscreen_area, AI_OFFSCREEN_INFO,
                          &area_info.ai_offscreen_info);
        }
    }
    if (core_status != OK)
    {
        DBG((CVR_ERR, MOD_LGC, "Insufficient memory to allocate offscreen area\n"));
    }
    /* SMReleaseSemaphore(); */
    return (CORE_STATUS);
}


/*******************************************************************************
 *
 *  Function Name :  APIReleaseOffscreenPosition
 *  Description   :  This will only release the position immediately if it is the last position
 *					 that was allocated; otherwise the release will be postponed until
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
STATUS APIReleaseOffscreenPosition(TAG offscreen_area, USHORT width,
                                   USHORT height, USHORT x, USHORT y)
{

    OFFSCREEN_POSITION *pos = NULL;
    AREA_INFO area_info;
    BOOLEAN changed = FALSE; /* set when area_info has been changed */
    USHORT  core_status     = OK;
    /* SMWaitOnSemaphore(); */
    SMGetOffScreenAreaInfo(offscreen_area, AI_ALL_FIELDS, &area_info);

    /* look for this position in the linked list, and free it if it's there */
    for(pos=area_info.ai_offscreen_info.positions; pos != NULL; pos=pos->next)
    {
        if(pos->x      == x      &&
           pos->y      == y      &&
           pos->width  == width  &&
           pos->height == height)
        {
            if(!pos->free)
            {
                pos->free = TRUE;

                break;
            }else{
                DBG((CVR_MJR, MOD_LGC, "Offscreen area should already have been freed; trying again\n"));
                break;
            }
        }
    }
    if(pos != NULL)
    {
        /* Position was in the list, and has now been freed.  We
           should now permanently remove all free items from the top
           of the list (including this one, if it happened to be at
           the top). */

        while(area_info.ai_offscreen_info.positions &&
              area_info.ai_offscreen_info.positions->free)
        {
            OFFSCREEN_POSITION *next =
                area_info.ai_offscreen_info.positions->next;
            STATUS s = SMReleaseOffscreenPositionFromArea(&area_info,
                            area_info.ai_offscreen_info.positions->width,
                            area_info.ai_offscreen_info.positions->height,
                            area_info.ai_offscreen_info.positions->x,
                            area_info.ai_offscreen_info.positions->y);
            daVinciHEAP_free(area_info.ai_offscreen_info.positions);
            area_info.ai_offscreen_info.positions = next;
            changed = TRUE;
            if(s != OK)
            {
                core_status = FAIL;
                /* but don't break; we may need to remove more items
                   from the linked list */
            }
        }
    }else{
        /* This should catch the case where the browser (from image.c)
           tries to release areas which haven't been allocated yet (as
           their data is still pending from the OFS).  In that case,
           we get passed y=0, which will never have been used for a
           valid area.

           It'll also catch attempts to free the hourglass area when
           it wasn't there to start with. */
        core_status = FAIL;
        DBG((CVR_ERR, MOD_LGC, "Attempting to release unallocated offscreen position.\n"));
    }

    if(changed)
        SMSetOffSCreenAreaInfo(offscreen_area, AI_OFFSCREEN_INFO,
                      &area_info.ai_offscreen_info);
    /* SMReleaseSemaphore(); */
    return (core_status);
}

/******************************************************************************
 *
 *  Function Name : SMReleaseSemaphore
 *  Description   : This routine releases the semaphore by setting its value to   0
 *                          This function is used by APIFadeOSDArea & APISlideOSDArea
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : No return value
 *
 ******************************************************************************/
/* Semaphore used in Screenmanager */
void SMReleaseSemaphore(void)
{

   /*   OSSemPost(sem_id); */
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
#if 0
    static BOOLEAN initialised = FALSE; /* ensures semaphore created only once */
           UBYTE    err;                /* returned error code from OSSemPend  */

    /* create and initialise the semaphore only once */

    if (initialised == FALSE)
    {
        sem_id = OSSemCreate(1);

        initialised = TRUE;
    }

    OSSemPend(sem_id, 0, &err);
#endif
}

void AreaListReleaseSemaphore(void)
{
    OSSemPost(area_list_sem_id);
}
void AreaListWaitOnSemaphore(void)
{
    static BOOLEAN initialised = FALSE; /* ensures semaphore created only once */
           UBYTE    err;                /* returned error code from OSSemPend  */

    /* create and initialise the semaphore only once */

    if (initialised == FALSE)
    {
        area_list_sem_id = OSSemCreate(1);
        if (area_list_sem_id == NULL)
        {
            /*TODO: Print FATAL ERROR and exit */
            return;
        }
        initialised = TRUE;
    }
    OSSemPend(area_list_sem_id, 0, &err);
}

/* Resizes the existing area to the given size */
STATUS ResizeArea(TAG area_tag, USHORT x1, USHORT y1, USHORT  x2, USHORT y2)
{
    DAVINCI_DECL;
    LGDavinciArea *da = (LGDavinciArea *)GetAreaPointer(area_tag);
    hDavinciCanvas osd_canvas = NULL, mem_canvas = NULL;

    if (da == NULL)
        return ERROR;

    if( da->x == x1 && da->y == y1 && da->w == x2 - x1 && da->h == y2 - y1)
    {
        /* Don't resize as the new size is same as the existing area */
        return OK;
    }
    else
    {

        DAVINCI(daVinci3_CreateCanvas(LGClientID, "OSD1", x1, y1 /*+Y_OFFSET*/, x2 - x1+1, y2 - y1+1, &osd_canvas));
        if(da->hidden == TRUE)
        {
            DAVINCI(daVinci3_CreateCanvas(LGClientID, "DYNAMIC_MEMORY", 0, 0, x2 - x1+1, y2 - y1+1, &mem_canvas));
            DAVINCI(daVinci3_Blit(LGClientID, mem_canvas, 0, 0, da->w-1, da->h-1, da->mem_canvas, 0, 0, da->w -1, da->h -1, 0, BLITMODE_NO_TRANSPARENT));
            daVinci3_DestroyCanvas(LGClientID, &da->mem_canvas);
        }
        else
        {
            DAVINCI(daVinci3_Blit(LGClientID, osd_canvas, 0, 0, da->w-1, da->h-1, da->canvas, 0, 0, da->w -1, da->h -1, 0, BLITMODE_NO_TRANSPARENT));
        }
        daVinci3_DestroyCanvas(LGClientID, &da->canvas);

        DAVINCI_IF
        {
            da->mem_canvas = mem_canvas;
            da->canvas = osd_canvas;
            da->x = x1;
            da->y = y1;
            da->w = x2 - x1 +1;
            da->h = y2 - y1 + 1;
        }
    }
    return CORE_STATUS;
}
STATUS LGResizeArea(TAG area_tag, USHORT x1, USHORT y1, USHORT  x2, USHORT y2)
{
    STATUS status= OK;
    AreaListWaitOnSemaphore();
    status = ResizeArea( area_tag,  x1, y1,  x2,  y2);
    AreaListReleaseSemaphore();
    return status;
}

#ifdef CDI_IMPLEMENTATION
static STATUS createOSDPlanes(const OSDAREA *area, LG_AREA_TYPE area_type, void **planeID)
{
    STATUS status= ERR_DAVINCI_OK;
    DavinciPlaneParams planeParam = {NULL};

    switch(area_type)
    {
        case AREA_TYPE_OSD1:
            planeParam.name = "VISIBLE_SCREEN";
            planeParam.visible = TRUE;
            planeParam.zOrder = 1;
            break;
        case AREA_TYPE_OFFSCREEN:
            planeParam.name = "OFF_SCREEN";
            planeParam.visible = FALSE;
            planeParam.zOrder = 0;
            break;
        default:
            DBG((CVR_ERR, MOD_LGC, "createOSDPlanes - area type is invalid "));
            return ERR_DAVINCI_BADPARAM;
    }
    planeParam.type = PLANE_TYPE_SURFACE;
    planeParam.globalAlpha = 255;
    planeParam.size.width = area->width;
    planeParam.size.height = area->height; 
    planeParam.inputWindow.x = 0;
    planeParam.inputWindow.y = 0;
    planeParam.inputWindow.width = area->width;
    planeParam.inputWindow.height = area->height;
    planeParam.outputWindow.x = area->x_start;
    planeParam.outputWindow.y = area->y_start;
    planeParam.outputWindow.width = area->width;
    planeParam.outputWindow.height = area->height;
    planeParam.appID = (void *)DAVINCI_APP_ID_ONSCREEN;
    status = daVinci3_CreatePlane(LGClientID, &planeParam, planeID);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_PLN, "createOSDPlanes - Offscreen or onscreen Plane creation failed status: %d ",status));
    }
    else
    {
        DBG((CVR_MJR, MOD_PLN, "%p planeID is created \n",*planeID));
    }
     return status;
}
#endif /* CDI_IMPLEMENTATION */

STATUS APIGetPlaneID(TAG areaTag, void **planeID)
{
    STATUS status= OK;
    LGDavinciArea *area = NULL;
    AreaListWaitOnSemaphore();
    area = GetAreaPointer(areaTag);
    if (area != NULL && planeID != NULL)
    {
        *planeID = area->planeID;
    }
    else
    {
        DBG((CVR_ERR, MOD_LGC, "APIGetPlaneID - Invalid Arguments planeID = %p , area = %p \n",planeID, area));
        if (planeID != NULL)
        {
            *planeID = NULL;
        }
        status = FAIL;
    }  
    AreaListReleaseSemaphore();
    return status;
}

#endif  /*UNIT_TESTING */

/*Stubbing below API for enzbb1 (Android DTH) target in case of Droid build*/
#ifdef DISABLE_DROID_GRAPHICS
STATUS APIShowArea(TAG area_tag,BOOLEAN show)
{
    STATUS rc = OK;
    return rc;
}
#else
STATUS APIShowArea(TAG area_tag, BOOLEAN show)
{
    STATUS status= OK;
    AreaListWaitOnSemaphore();
    status = ShowArea(area_tag, show);
    AreaListReleaseSemaphore();
    return status;
}
#endif

