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
*  File Name           : sm_priv.h
*  Author              : A.J. Goodwin
*  Originated          :
*
*  Description         : Screen Manager's private header file
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*               Issue             Author           Date        Time
*  $Revision:   1.6  $$Author:   muralitharans  $$Date:   May 11 2005 12:24:26  $
*
******************************************************************************/
                                 
#ifndef SM_PRIV_INCLUDED
#define SM_PRIV_INCLUDED

#define MAX_OSD_AREAS 42  /* Maximum number of OSD areas for 625 line system given min height = 2, and only one osd per line  */
#define MAX_X_COORDS  719
#define MAX_PAL_Y_COORDS   575 
#define MAX_NTSC_Y_COORDS  479 

/* local includes */
/* any drivers other than issue two require an offset of 2
 */

#ifdef HDI2
#define API_Y_OFFSET 0
#else
#define API_Y_OFFSET 2
#endif
 
/* area info field identifiers */ 

#define AI_ALL_FIELDS  (0)
#define AI_HDI_TAG          (1)
#define AI_X_START          (2)
#define AI_Y_START          (3)
#define AI_WIDTH            (4)
#define AI_HEIGHT           (5)
#define AI_COLDEPTH         (6)
#define AI_PALETTE          (7)
#define AI_QINFO            (8)
#define AI_NEXT             (9)
#define AI_PREV             (10)
#define AI_STATUS           (11)
#define AI_USED             (12)
#define AI_PRIORITY         (13)
#define AI_TAG_INDEX        (14)
#define AI_HEAD             (15)
#define AI_TAIL             (16) 
#define AI_AREA             (17)
#define AI_TASK_ID          (18)
#define AI_AREA_TYPE        (19)
#define AI_OFFSCREEN_INFO   (20)

   
/* enumerated types */   

/* structures, unions */  
 
typedef UBYTE PRIORITY;

typedef struct OFFSCREEN_POSITION
{
    struct OFFSCREEN_POSITION *next; /* next in singly-linked list */
    USHORT x; /* dimensions of this position */
    USHORT y;
    USHORT width;
    USHORT height;
    BOOLEAN free; /* TRUE when position is freed, and waiting to be removed from OSD */
} OFFSCREEN_POSITION;

typedef struct _offscreen_area_info
{
    USHORT x_start;
    USHORT y_start;
    USHORT y_next;
    OFFSCREEN_POSITION *positions; /* list of allocated positions */
} OFFSCREEN_INFO;

typedef struct area_info
{          
    TAG                 ai_hdi_tag;
    OSDAREA             ai_area;
    AREA_TYPE           ai_area_type;
    OFFSCREEN_INFO      ai_offscreen_info;
    OS_EVENT            *ai_qinfo;
    enum AREA_STATUS    ai_status;
    BOOLEAN             ai_used;
    PRIORITY            ai_priority;
    UBYTE               ai_task_id;
    struct area_info    *ai_next;
    struct area_info    *ai_prev;
} AREA_INFO;

/* task screen priorities the lower the number the higher the priority */
#define APP_FL_SCRN_PRIORITY 0  /* application full screen priority    */
#define FPT_SCRN_PRIORITY 1     /* fingerprinting priority */
#define APP_PT_SCRN_PRIORITY 2  /* application part screen priority - enabled for high priority fprint*/
#define SUB_SCRN_PRIORITY 3     /* subtitles priority      */
 
/* function prototypes for private functions      */ 

STATUS SMCreateListItem(const OSDAREA *new_info, TAG *area_tag);
BOOLEAN SMSpaceToCreate(void);
void SMAddItemToList(TAG area_tag);
void SMDeleteListItem(TAG area_tag);
void SMSetAreaInfo(TAG area_tag, USHORT field, void *value);
void SMGetAreaInfo(TAG area_tag, USHORT field, void *value);
BOOLEAN SMDoesAreaTagExist(TAG area_tag);
BOOLEAN SMOkToCreate(TAG *conflicts, USHORT num_areas, const OSDAREA *area);
STATUS SMOSDAreaDeleted(TAG *area_tag, USHORT num_areas);
BOOLEAN SMOSDCoordsOK(const OSDAREA *area, USHORT num_areas);
STATUS SMCreateOSDArea(const OSDAREA *area, TAG *conflict, USHORT num_areas, TAG *area_tag, AREA_TYPE area_type);
STATUS SMAreaListConflicts(const OSDAREA *area, USHORT num_areas, TAG *conflict, USHORT *num_conflicts, AREA_TYPE area_type);
STATUS SMSendMessage(TAG area_tag);
PRIORITY SMGetCurrTaskPriority(const OSDAREA *area);
OS_EVENT *SMGetCurrTaskMessageQ(void);
void SMSortOSDList(void);
STATUS SMFreeOSDArea(TAG area_tag);
STATUS SMRequestOSDArea(const OSDAREA *area, TAG *area_tag, AREA_TYPE area_type);
STATUS SMShowArea(TAG area_tag, BOOLEAN show);
STATUS SMClearOSDArea(TAG area_tag, UBYTE bg_colour);
void SMWaitOnSemaphore(void);
void SMReleaseSemaphore(void);
extern BOOLEAN DriverSupportsOSD(COLOUR_DEPTH depth, USHORT end_y);

STATUS SMGetFreeOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT *x, USHORT *y);
STATUS SMReleaseOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT x, USHORT y);

/* external data references */  


/* macros */

#endif


