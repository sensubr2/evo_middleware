/*****************************************************************************
 *  Copyright (c) 2001  : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name            : XTV
 *  Task/Module Name        :
 *  File Name               : cridsrs.c
 *  Author                  : NDS
 *  Creation Date           :
 *
 *  Description             : Defines API's for the Content Reference Identifier
 *                          : Search Request Store.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *
 *  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:14:06  $
 *
 ******************************************************************************/

/* ANSI includes */
#include <string.h>         /* memcpy, strlen, etc. */

/* General includes */
#include "ucos.h"           /* OS API's */

/* API includes */
#include "apitype.h"        /* STATUS definition */
#include "api_cmm.h"        /*Neede for Crcommon.h*/
#include "apixdbg.h"
#include "apirtc.h"

/* External includes */
#include "xt_t048.h"
#include "xpush_types.h"    /* Needed for crievent.h */
#include "cridres.h"

/* Intermodule includes */
#include "coretask.h"       /* Needed for CRI_TASK */
#include "crcommon.h"       /* Common CRID types */
#include "crievent.h"       /* Type CR_I_ADD_CRID needed */
#include "crsevent.h"       /* Type CR_I_ADD_CRID needed */
#include "rtc.h"
#include "cridsrs.h"        /* CRID Search Request Store API */
#include "crparser.h"       /* CRID parser API's */
#include "coredbg.h"

/* local constants, not macros */
/* --NONE-- */

/*
 * The following #defines are used to dimension the size of internal structures
 */


#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
USHORT g_last_imm_searched_index; /*index in cridStore[] correspoding to the last crid search during
                                    immediate search*/
USHORT g_last_bg_searched_index;  /*index in cridStore[] correspoding to the last crid search during
                                    periodic search*/

CRS_SEARCH_STATE g_immediate_search_state = CRS_SEARCH_STATE_NOT_STARTED; /*indicates state of immediate search at any given time*/
CRS_SEARCH_STATE g_background_search_state = CRS_SEARCH_STATE_NOT_STARTED; /*indicates state of periodic search at any given time*/
#ifdef XPUSH_USED
CRS_SEARCH_STATE g_push_crid_search_state = CRS_SEARCH_STATE_NOT_STARTED; /*indicates state of push search at any given time*/
#endif
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
CRS_SEARCH_STATE g_cser_crid_search_state = CRS_SEARCH_STATE_NOT_STARTED; /*indicates state of consecutive event search at any given time*/
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/


/* local enumerations */
typedef enum
{
    SRS_MATCHED_EVENT = 0,
    SRS_SEARCH_ITEM
}SRS_MEMORY_TAG;

typedef struct _matched_event_store
{
    XCRID_HANDLE handle;     /* unique CRID handle */
    XUSHORT searchTag;    /* unique Search TAG */
    XRESOLVE_INFO info;    /*Crid Resolution info*/
    BOOLEAN sentInfo;        /* Has the information been requested. */
}MATCHED_EVENT_STORE;

typedef struct _crid_search_item
{
    SRS_REQUEST_ITEM item;  /* CRID added via an add request */
}CRID_SEARCH_ITEM;

typedef struct _matched_event_item
{
    XRESOLVE_INFO info;     /* Matched event information */
}MATCHED_EVENT_ITEM;

extern XCRIDRES_HANDLE outStandingHandles[MAX_PENDING_HANDLES];

/* local data created */
static XULONG scridCounter;     /* Number of series CRID's */
static XULONG pcridCounter;     /* Number of push CRID's */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
static XULONG cserCridCounter;     /* Number of consecutive event CRID's */
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

/*
 * Indicates if information can  be added to the Search request store
 */
static BOOLEAN srsActivated = FALSE;

#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
UNIQUE_SEARCH_HANDLE cridStore[MAX_UNIQUE_CRID_IDS]; /* Crid Request store */
#else
static UNIQUE_SEARCH_HANDLE cridStore[MAX_UNIQUE_CRID_IDS]; /* Crid Request store */
#define MAX_STORED_PUSH_CRID (10)  /* Maximum outstanding PUSH CRID allowed */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
#define MAX_STORED_CSER_CRID (2)  /* Maximum outstanding CE CRID allowed */
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

#endif

#ifdef XPUSH_USED
BOOLEAN CheckIfPushCridRegistered(XULONG push_id);
#endif

static MATCHED_EVENT_STORE meStore[MAX_MATCHING_EVENTS];   /* Matched event store */

/*  Crid Type to return back, when CridSRSgetNext() is called */
static CR_SEARCH_TYPE cridSearchType = CR_NOT_SET;



/* local function prototypes */
static XULONG getSearchTag(SRS_MEMORY_TAG eventTag, XULONG * arrayIndex,
                                                  XCRID_HANDLE * cridHandle);
static void populateXresolve(XRESOLVE_INFO * xResolveInfo,
                                                  const CR_EVENT_DATA  * eventData);
static void CridSRSstoreHandle( const XCRID_HANDLE * crid_handle );

static void CopyXLocator(XLOCATOR_EVENT *event_ref_1, XLOCATOR_EVENT *event_ref_2);

/* local macros */
#define EMPTY_ID    INVALID_SEARCH_TAG                  /* Invalid search ID value */

/*
 * Definitions are in Xsignup.h, however currently including header files
 * causes compilation problems.
 */
#ifndef XSIGNUP_ILLEGAL_ROW
#define XSIGNUP_ILLEGAL_ROW (0)         /*illegal signup row*/
#endif

#ifndef XSIGNUP_ILLEGAL_ID
#define XSIGNUP_ILLEGAL_ID (0)          /*illegal signup id*/
#endif

/******************************************************************************
 * Public function definitions
 ******************************************************************************/

#if defined (ENABLE_MHSI_SUPPORT)
/******************************************************************************
 *
 *  Function Name : UpdateSearchFlagInCridStore
 *  Description   : This function resumes sets or resets depending on the mask_state
 *                  ALL the crids in cridStore[] to the value of search_mask
 *
 *  Parameters    : search_mask : mask to be set/rest can be one of:
 *                                IMM_SEARCH_MASK, BG_SEARCH_MASK, PUSH_SEARH_MASK
 *                  mask_state  : activity to perform for mask on all crids of cridStore
 *                                (MASK_SET/ MASK_RESET)
 *  Returns       : status
 *****************************************************************************/
STATUS UpdateSearchFlagInCridStore(ULONG search_mask, ULONG mask_state)
{
    XUSHORT local_search_tag = 0;
    STATUS status = OK;

    if (CridSRSsize())
    {
        if (MASK_SET == mask_state)
        {
            for(local_search_tag = 0; local_search_tag < MAX_UNIQUE_CRID_IDS; local_search_tag++)
            {
                if ((XSIGNUP_ILLEGAL_ROW != cridStore[local_search_tag].handle.row)
                    && (XSIGNUP_ILLEGAL_ID != cridStore[local_search_tag].handle.id))
                {
                    cridStore[local_search_tag].search_mask |= search_mask;
                }
            }
        }
        else if (MASK_RESET == mask_state)
        {
            for(local_search_tag = 0; local_search_tag < MAX_UNIQUE_CRID_IDS; local_search_tag++)
            {
                if ((XSIGNUP_ILLEGAL_ROW != cridStore[local_search_tag].handle.row)
                    && (XSIGNUP_ILLEGAL_ID != cridStore[local_search_tag].handle.id))
                {
                    cridStore[local_search_tag].search_mask &= (~search_mask);
                }
            }
        }
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}
/******************************************************************************
 *
 *  Function Name : UpdateSearchFlagForCridInCridStore
 *  Description   : This function resumes sets or resets depending on the mask_state
 *                  a particular crid in cridStore[] to the value of search_mask
 *
 *  Parameters    : search_id   : index in cridStore[] for which the mask should be
 *                                set/reset
 *					search_mask : mask to be set/rest can be one of:
 *                                IMM_SEARCH_MASK, BG_SEARCH_MASK, PUSH_SEARH_MASK
 *                  mask_state  : activity to perform for mask on all crids of cridStore
 *                                (MASK_SET/ MASK_RESET) *
 *  Returns       : status
 *****************************************************************************/
STATUS UpdateSearchFlagForCridInCridStore(CR_SEARCH_ID search_id, ULONG search_mask, ULONG mask_state)
{
    STATUS status = OK;

    if (CridSRSsize())
    {
        if ((XSIGNUP_ILLEGAL_ROW != cridStore[search_id].handle.row)
            && (XSIGNUP_ILLEGAL_ID != cridStore[search_id].handle.id)                )
        {
            if (MASK_SET == mask_state)
            {
                cridStore[search_id].search_mask |= search_mask;
            }
            else if (MASK_RESET == mask_state)
            {
                cridStore[search_id].search_mask &= (~search_mask);
            }
        }
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : UpdateSearchState
 *  Description   : This function updates the state of the search indicated by search
 *                  mask. If none of the crids in cridStore are set with the search mask,
 *                  then the search state is set to CRS_SEARCH_STATE_COMPLETED.
 *
 *  Parameters    : search_mask : mask to be set/rest can be one of:
 *                                IMM_SEARCH_MASK, BG_SEARCH_MASK, PUSH_SEARH_MASK
 *
 *  Returns       : none
 *****************************************************************************/
void UpdateSearchState(ULONG search_mask)
{
    XUSHORT local_search_tag = 0;
    XUSHORT search_count = 0;

    if (CridSRSsize())
    {
        for(local_search_tag = 0; local_search_tag < MAX_UNIQUE_CRID_IDS; local_search_tag++)
        {
            if ((XSIGNUP_ILLEGAL_ROW != cridStore[local_search_tag].handle.row)
                && (XSIGNUP_ILLEGAL_ID != cridStore[local_search_tag].handle.id)
                && (search_mask & cridStore[local_search_tag].search_mask))
            {
                search_count++;
            }
        }

        if (search_count == 0 )
        {
            if ( IMM_SEARCH_MASK == search_mask)
            {
                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateSearchState", "Immediate search completed"));
                SetImmediateSearchState (CRS_SEARCH_STATE_COMPLETED);
                g_last_imm_searched_index = 0;

            }
            else if ( BACK_SEARCH_MASK == search_mask)
            {
                SetBackgroundSearchState (CRS_SEARCH_STATE_COMPLETED);
                ClearSearchTimer(SEARCH_TIMER_BG);
                g_last_bg_searched_index = 0;
                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateSearchState", "Background search completed"));
            }
#ifdef XPUSH_USED
            else if ( PUSH_SEARCH_MASK == search_mask)
            {
                SetPushCridSearchState (CRS_SEARCH_STATE_COMPLETED);
            }
#endif
        }
    }
}

/******************************************************************************
 *  Function Name : GetImmediateSearchState
 *  Description   : This function returns the state of the Immediate search
 *  Returns       : search state
 *****************************************************************************/
CRS_SEARCH_STATE GetImmediateSearchState (void)
{

    return g_immediate_search_state;
}

/******************************************************************************
 *  Function Name : GetBackgroundSearchState
 *  Description   : This function returns the state of the Periodic (BG) search
 *  Returns       : search state
 *****************************************************************************/
CRS_SEARCH_STATE GetBackgroundSearchState (void)
{
    return g_background_search_state;
}

#ifdef XPUSH_USED
/******************************************************************************
 *  Function Name : GetPushCridSearchState
 *  Description   : This function returns the state of the Push search
 *  Returns       : search state
 *****************************************************************************/
CRS_SEARCH_STATE GetPushCridSearchState (void)
{
    return g_push_crid_search_state;
}
#endif

/******************************************************************************
 *  Function Name : SetImmediateSearchState
 *  Description   : This function sets the state of Immediate search
 *  Returns       : none
 *****************************************************************************/
void SetImmediateSearchState (CRS_SEARCH_STATE search_state)
{
    g_immediate_search_state = search_state;
}
/******************************************************************************
 *  Function Name : SetBackgroundSearchState
 *  Description   : This function sets the state of Periodic search
 *  Returns       : none
 *****************************************************************************/
void SetBackgroundSearchState (CRS_SEARCH_STATE search_state)
{
    g_background_search_state = search_state;
}

#ifdef XPUSH_USED
/******************************************************************************
 *  Function Name : SetPushCridSearchState
 *  Description   : This function sets the state of Push search
 *  Returns       : none
 *****************************************************************************/
void SetPushCridSearchState (CRS_SEARCH_STATE search_state)
{
    g_push_crid_search_state = search_state;
}
#endif
#endif /*ENABLE_MHSI_SUPPORT*/

#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
STATUS GetSearchTagByCridHandle(CRI_NODE *cri_node, CR_SEARCH_ID *search_id)
{
    UBYTE i = 0;
    STATUS status = NOT_OK;

    for (i = 0; i< MAX_UNIQUE_CRID_IDS; i++)
    {
        if ((cridStore[i].handle.id == cri_node->handle.id) && (cridStore[i].handle.row == cri_node->handle.row))
        {
            *search_id = cridStore[i].searchTag;
            status = OK;
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSearchTagByCridHandle", "Found in CRID STORE id [%d] row [%d] CRID ID [%d]",cri_node->handle.id, cri_node->handle.row,
                                                                       cri_node->crid_id));
            break;
        }
    }

    return status;
}
#endif



/*******************************************************************************
 *
 *  Function Name     : CridSRSfind
 *  Description          : Retrieves the information associated with a CRID
 *                              based on a unique search ID.
 *
 *  Parameters          : searchID : unique search identifier
 *                            : requestItem: CRID item to return
 *  Changes             : requestItem
 *  Returns               : OK if search item is found, else NOT_OK.
 *
 ******************************************************************************/
STATUS CridSRSfind(const CR_SEARCH_ID searchId, SRS_REQUEST_ITEM * requestItem)
{
    STATUS retVal = NOT_OK;
    BOOLEAN found = FALSE;
    XULONG lp = 0;

    /* Normal pointer defence check */
    if (requestItem == NULL)
    {
        return NOT_OK;
    }

    /* Initialise the search request item */
    memset(requestItem, 0x00, sizeof(SRS_REQUEST_ITEM));

    /* Find the search ID requested */
    for (lp = 0; (lp < MAX_UNIQUE_CRID_IDS) && !found; lp++)
    {
        if (cridStore[lp].searchTag == (XUSHORT)searchId)
        {
            found = TRUE;
        }
    }

    /* Return the item if found */
    if (found == TRUE)
    {
        --lp; /* Adjust index */

        /* Copy requested information */
        requestItem->searchId = searchId;
        requestItem->type = cridStore[lp].cridType;
        requestItem->crid_id= cridStore[lp].crid_id;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
         requestItem->service = cridStore[lp].service;
         requestItem->start_time = cridStore[lp].start_time;
         requestItem->duration = cridStore[lp].duration;
			requestItem->start_guard_duration = cridStore[lp].start_guard_duration;
			requestItem->end_guard_duration = cridStore[lp].end_guard_duration;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

        retVal = OK;
    }

    return (retVal);
}

/*******************************************************************************
 *
 *  Function Name     : CridSRSbegin
 *  Description       : Forces retrieval of get next item to start from the first
 *                           item in the search request store, for any or a particular
 *                           crid type.
 *
 *  Parameters        : None
 *  Changes           : Reset the sentInfo indicator in the cridStore
 *  Returns            : N/A
 *
 ******************************************************************************/
void CridSRSbegin(const CR_SEARCH_TYPE searchType)
{
    UBYTE lp = 0;

    /*
     * Just reset the sent indicator, to force CridSRSgetNext()
     * to start from the first item for a particular crid type
     */
    for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++)
    {
        /*
        * Only reset the sentInfo flag for a particular crid type.
        */
        if (cridStore[lp].cridType == searchType)
        {
#if !defined (ENABLE_MHSI_SUPPORT)
            cridStore[lp].sentInfo = FALSE;
#endif
        }
    }

    /*
     * Remember the searchType so that CridSRSgetNext() will only return
     * this particular type.
     */
    cridSearchType = searchType;
}

/*******************************************************************************
 *
 *  Function Name     : CridSRSsize
 *  Description       : Returns the number of items stored in the search request
 *                      store.
 *
 *  Parameters        : None
 *  Changes           : N/A
 *  Returns           : Number of items held in the search request store
 *
 ******************************************************************************/
XULONG CridSRSsize(void)
{
     /*
     * Just return the total number of series crids, as this will
     * reflect the total number of items held.
     */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
   CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CridSRSsize", "Crid size=%d", (scridCounter + pcridCounter + cserCridCounter)));

   return (scridCounter + pcridCounter + cserCridCounter);

#else
     CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CridSRSsize", "Crid size=%d", (scridCounter + pcridCounter)));
     return (scridCounter + pcridCounter);
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
}

/*******************************************************************************
 *
 *  Function Name   : CridSRSinsert
 *  Description     : Stores a new search within the search request store
 *
 *  Parameters      : cridItem : CRID search  to add.
 *                        : searchID : new search ID to return
 *  Changes         : The search Item list, counters and searchID;
 *  Returns         : OK otherwise an error
 *
 ******************************************************************************/
STATUS CridSRSinsert(CRI_PL_ADD_CRID * cridItem, CR_SEARCH_ID * searchID)
{
    CR_SEARCH_TYPE cridType = CR_NOT_SET;
    STATUS retVal = NOT_OK;
    XUSHORT newItem_tag = INVALID_SEARCH_TAG;
    XULONG cridIndex = 0;

    /*
     * Reset the searchID. so that any failures will return
     * a search ID of zero.
     */
    *searchID = EMPTY_ID;

    /* Double check that this is actual a new CRID handle */
    if (CridSRSexist( &cridItem->cridHandle  ) == TRUE)
    {
        /* Received a duplicated crid handle */
        return retVal;
    }

    /* It is now safe to store the new CRID handle */
    CridSRSstoreHandle( &cridItem->cridHandle );

    /*Get a search tag*/
    newItem_tag = (XUSHORT)getSearchTag(SRS_SEARCH_ITEM, &cridIndex, &cridItem->cridHandle);
    cridType = cridItem->cridType;

    if (newItem_tag != INVALID_SEARCH_TAG && cridIndex < MAX_UNIQUE_CRID_IDS )
    {
        cridStore[cridIndex].cridType = cridType;
        cridStore[cridIndex].searchTag = newItem_tag;
        cridStore[cridIndex].crid_id = cridItem->crid_id;


#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        cridStore[cridIndex].start_time = cridItem->start_time;
        cridStore[cridIndex].duration = cridItem->duration;
        cridStore[cridIndex].service = cridItem->service;
        cridStore[cridIndex].start_guard_duration = cridItem->start_guard_duration;
        cridStore[cridIndex].end_guard_duration = cridItem->end_guard_duration;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

        /* Remember the new unique search Id */
        *searchID = (CR_SEARCH_ID)newItem_tag;

        /* Keep a track of the type of CRID */
        if (cridType == CR_S_CRID)
        {
            ++scridCounter;
        }
        if (cridType == CR_P_CRID)
        {
            ++pcridCounter;
        }

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
         if (cridType == CR_CSER_CRID)
         {
             ++cserCridCounter;
         }
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

        retVal = OK;
    }

    return retVal;
}

/*******************************************************************************
 *
 *  Function Name   : CridSRSerase
 *  Description     : Remove a CRID search from the store
 *
 *  Parameters      : cridItem - Contains the handle for the unique CRID.
 *                        : searchID - The search ID associated with the handle.
 *  Changes         : N/A
 *  Returns         : OK othrwise an error
 *
 ******************************************************************************/
STATUS CridSRSerase(const CRI_PL_DELETE_CRID * cridItem,
                                         CR_SEARCH_ID * searchID)
{
    CR_SEARCH_TYPE cridType = CR_NOT_SET;
    STATUS retVal = NOT_OK;
    USHORT  lp = 0;

    /* Defensive check for NULL pointers */
    if ((cridItem == NULL) || (searchID == NULL))
    {
        return retVal;
    }

    *searchID = EMPTY_ID;

    /*
     * Delete the item from the CRID store.
     */
    for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp ++)
    {
        if ((cridStore[lp].handle.id == cridItem->cridHandle.id) &&
            (cridStore[lp].handle.row == cridItem->cridHandle.row))
        {
            /* Remember the unique search ID */
            *searchID = (CR_SEARCH_ID)cridStore[lp].searchTag;

            /* Keep a track of the CRID type */
            cridType = cridStore[lp].cridType;

            /* Keep a track of the CRID type deleted */
            if ((cridType == CR_S_CRID) && (scridCounter>0))
            {
                --scridCounter;
            }
            if ((cridType == CR_P_CRID) && (pcridCounter>0))
            {
                --pcridCounter;
            }

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
            if ((cridType == CR_CSER_CRID) && (cserCridCounter>0))
            {
                --cserCridCounter;
            }
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

            /* Mark the array index as free */
            memset(&cridStore[lp], 0x00, sizeof(UNIQUE_SEARCH_HANDLE));
            break;    /* Stop checking the CRID store */
        }
    }

    /*
     *  Verify that the search ID was found  & Delete all matching event information.
     */
    if (*searchID != EMPTY_ID)
    {
        for (lp = 0; lp < MAX_MATCHING_EVENTS; lp ++)
        {
            if ((meStore[lp].handle.id == cridItem->cridHandle.id) &&
                (meStore[lp].handle.id == cridItem->cridHandle.row))
            {
                /* Mark the array index as free */
                memset(&meStore[lp], 0x00, sizeof(MATCHED_EVENT_STORE));
                meStore[lp].searchTag = INVALID_SEARCH_TAG;
                break;    /* Stop checking the event store */
            }
        }
        retVal = OK;
    }

    return retVal;
}

/*******************************************************************************
 *
 *  Function Name   : CridSRSreleaseInfo
 *  Description     : Remove a CRID handle from the store
 *
 *  Parameters      : handle - handle to be removed.
 *  Changes         : N/A
 *  Returns         : N/A
 ******************************************************************************/
void CridSRSreleaseInfo(const XCRID_HANDLE * handle)
{
    CRI_PL_DELETE_CRID cridItem;
    CR_SEARCH_ID searchId;

    cridItem.cridHandle.id  = handle->id;
    cridItem.cridHandle.row = handle->row;
    (void)CridSRSerase(&cridItem, &searchId);
}

/*******************************************************************************
 *
 *  Function Name   : CridSRSreleaseResult
 *  Description     : Remove the result of a matched event store item.
 *
 *  Parameters      : handle - handle to be removed.
 *  Changes         : N/A
 *  Returns         : N/A
 ******************************************************************************/
void CridSRSreleaseResult(const XCRIDRES_HANDLE handle)
{
    USHORT lp = 0;

           CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridSRSreleaseResult", "Handle:%d", handle));
    for (lp = 0; lp < MAX_MATCHING_EVENTS; lp++)
    {
        if (handle == (XCRIDRES_HANDLE)meStore[lp].searchTag)
        {
            memset(&meStore[lp], 0x00, sizeof(MATCHED_EVENT_STORE));
            meStore[lp].searchTag = INVALID_SEARCH_TAG;

            break; /* Stop searching the matched event store */
        }
    }
}

/*******************************************************************************
 *
 *  Function Name   : CridSRSclear
 *  Description     : Clears all the items within the search request store for a
 *                    specific crid type
 *
 *  Parameters      : cridType - The type of CRID in the store to clear.
 *  Changes         : N/A
 *  Returns         : N/A
 *
 ******************************************************************************/
void CridSRSclear(const CR_SEARCH_TYPE cridType)
{
    UBYTE lp = 0;

    /* Delete all items in the store */
    for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++)
    {
        /*
         * Currently all CRID types will be deleted.
         */
        if (cridStore[lp].searchTag != INVALID_SEARCH_TAG)
        {
            /* Delete CRID item */
            CridSRSreleaseInfo(&cridStore[lp].handle);
        }
    }

    /* reset counter */
    if(cridType == CR_S_CRID)
    {
        scridCounter = 0;
    }
    if(cridType == CR_P_CRID)
    {
        pcridCounter = 0;
    }
 #ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    if(cridType == CR_CSER_CRID)
    {
        cserCridCounter = 0;
    }
 #endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
}


#if defined (ENABLE_MHSI_SUPPORT)
/*******************************************************************************
 *
 *  Function Name     : CridSRSgetNextForSearchType
 *  Description       : Returns the next search item within the store.
 *
 *  Parameters        : requestItem - pointer to the next search item  or null
 *                                    when no items are present
 *                      preambleReq - include the CRID preamble in the return
 *                                    string
 *  Changes           : N/A
 *  Returns           : OK otherwise an error
 *
 ******************************************************************************/
STATUS CridSRSgetNextForSearchType( SRS_REQUEST_ITEM * requestItem, ULONG search_mask)
{
    USHORT lp = 0;
    STATUS retVal = NOT_OK;
    USHORT max_crid = MAX_UNIQUE_CRID_IDS;
    USHORT last_searched_index = 0;


    /* Check that the list is not empty */
    if (CridSRSsize() == 0)
    {
        return retVal;
    }

    if (IMM_SEARCH_MASK == search_mask)
    {
       last_searched_index = g_last_imm_searched_index;
    }
    else if (BACK_SEARCH_MASK == search_mask)
    {
       last_searched_index  = g_last_bg_searched_index;
    }


    /*
     * Find the next item that has not been sent to the search
     * task and pass it back.
     */

    for (lp = last_searched_index ; lp < max_crid; lp++)
    {
        /*
         * Since the item could be currently scattered in the
         * store, as the store is not currently re-ordered
         * when an item is deleted. Have to search through the
         * entire store skipping empty items.
         */
        if ((cridStore[lp].searchTag != INVALID_SEARCH_TAG) &&
            (cridStore[lp].search_mask & search_mask ))
        {
            /*
             * Check if  any CRID type can be returned, or a specific
             * type is required.
             */
            if (cridSearchType == CR_NOT_SET)
            {
                retVal = CridSRSfind((CR_SEARCH_ID)cridStore[lp].searchTag,
                                        requestItem);
                /*
                 * CridSRSfind() when called here should not really fail as the
                 * searchTag matches information in the store. If it does fail
                 * try and find another item to send back.
                 */
                if (retVal == OK)
                {
                   last_searched_index  = (USHORT)requestItem->searchId;

                   break; /* Stop searching the CRID store */
                }

            }  /* if (cridSearchType == CR_NOT_SET) */
        }

        /*Wrap around if the search has begun from index greater then 0*/
        if ((last_searched_index  > 0) && (lp == (MAX_UNIQUE_CRID_IDS - 1)))
        {
            lp = -1; /*to start from 0th index after lp++*/
            max_crid = last_searched_index ;

        }
    } /* for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++) */

    /*restore last searched index value to global */
    if (IMM_SEARCH_MASK == search_mask)
    {
       g_last_imm_searched_index = last_searched_index  ;
    }
    else if (BACK_SEARCH_MASK == search_mask)
    {
       g_last_bg_searched_index = last_searched_index ;
    }

    return retVal;
}
#else
/*******************************************************************************
 *
 *  Function Name     : CridSRSgetNext
 *  Description       : Returns the next search item within the store.
 *
 *  Parameters        : requestItem - pointer to the next search item  or null
 *                                    when no items are present
 *                      preambleReq - include the CRID preamble in the return
 *                                    string
 *  Changes           : N/A
 *  Returns           : OK otherwise an error
 *
 ******************************************************************************/

STATUS CridSRSgetNext( SRS_REQUEST_ITEM * requestItem)
{
    UBYTE lp = 0;
    STATUS retVal = NOT_OK;

    /* Check that the list is not empty */
    if (CridSRSsize() == 0)
    {
        return retVal;
    }

    /*
     * Find the next item that has not been sent to the search
     * task and pass it back.
     */
    for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++)
    {
        /*
         * Since the item could be currently scattered in the
         * store, as the store is not currently re-ordered
         * when an item is deleted. Have to search through the
         * entire store skipping empty items.
         */
        if ((cridStore[lp].searchTag != INVALID_SEARCH_TAG) &&
            (cridStore[lp].sentInfo == FALSE))
        {
            /*
             * Check if  any CRID type can be returned, or a specific
             * type is required.
             */
            if ((cridSearchType == CR_NOT_SET) ||
                (cridStore[lp].cridType == cridSearchType))
            {
                retVal = CridSRSfind((CR_SEARCH_ID)cridStore[lp].searchTag,
                                        requestItem);
                /*
                 * CridSRSfind() when called here should not really fail as the
                 * searchTag matches information in the store. If it does fail
                 * try and find another item to send back.
                 */
                if (retVal == OK)
                {
                   cridStore[lp].sentInfo = TRUE;

                   break; /* Stop searching the CRID store */
                }

            }  /* if (cridSearchType == CR_NOT_SET) */
        }
    }

    return retVal;
}
#endif


#ifdef ENHANCED_DB_CRID_SEARCH

/*******************************************************************************
 *  Function Name     : CridSRSgetNextSeriesCrid
 *  Description       : Returns the next valid crid item within the store.
 *
 *  Parameters        : requestItem - pointer to the next val;id crid item
 *                      crid_index - Index number from which loop has to search next valid series crid
 *  Changes           : N/A
 *  Returns           : OK otherwise an error
 ******************************************************************************/

STATUS CridSRSgetNextSeriesCrid( SRS_REQUEST_ITEM * requestItem,USHORT *crid_index,CR_SEARCH_TYPE  cridType)
{
    USHORT lp = 0;
    STATUS retVal = NOT_OK;

    /* Check that the list is not empty */
    if (CridSRSsize() != 0)
    {
        for (lp = *crid_index ; lp < MAX_UNIQUE_CRID_IDS ; lp++)
        {
            /*
             * Since the item could be currently scattered in the
             * store, as the store is not currently re-ordered
             * when an item is deleted. Have to search through the
             * entire store skipping empty items.
             */
            if (cridStore[lp].searchTag != INVALID_SEARCH_TAG)
            {
                if (cridStore[lp].cridType == cridType)
                {
                    /* Copy requested information and break the loop as valid crid is found*/
                    requestItem->searchId = cridStore[lp].searchTag;
                    requestItem->type = cridStore[lp].cridType;
                    requestItem->crid_id= cridStore[lp].crid_id;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
                    requestItem->service = cridStore[lp].service;
                    requestItem->start_time = cridStore[lp].start_time;
                    requestItem->duration = cridStore[lp].duration;
                    requestItem->start_guard_duration = cridStore[lp].start_guard_duration;
                    requestItem->end_guard_duration = cridStore[lp].end_guard_duration;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

                    lp++;
                    retVal = OK;
                    break;
                }
            }
        } /* for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++) */
   }
   else
   {
   /* If crid size is zero. we update the crid_index to Max value. To stop searching any furthur crid*/
    lp = MAX_UNIQUE_CRID_IDS;
   }

    *crid_index = lp; ;
    return retVal;
}

#endif

/*******************************************************************************
 *
 *  Function Name   : CridSRSgetInfo
 *  Description        : Populates an Xresolve_info structure based on stored
 *                          : information.
 *
 *  Parameters        : handle to Xresolve_info
 *                          : Xresolve_info to populate
 *  Changes           : N/A
 *  Returns             : OK if the data exist otherwise an error
 *
 ******************************************************************************/
STATUS CridSRSgetInfo(const XCRIDRES_HANDLE handle, XRESOLVE_INFO *info)
{
    XLOCATOR_EVENT * inData = NULL;
    XLOCATOR_EVENT * outData = NULL;
    STATUS retVal = NOT_OK;
    USHORT  lp = 0;
    USHORT  lp2 = 0;

    /* Normal pointer defence check */
    if (info == NULL)
    {
        return NOT_OK;
    }

    /*
     * Get the memory tag that contains the required information.
     */
    for (lp = 0; lp < MAX_MATCHING_EVENTS; lp ++)
    {
        if ((XCRIDRES_HANDLE)meStore[lp].searchTag == handle)
        {

            /* Store the handle the matched information relates to */
            info->crid.handle.id = meStore[lp].handle.id;
            info->crid.handle.row = meStore[lp].handle.row;
            info->crid.exp_time.time = meStore[lp].info.crid.exp_time.time;
            info->crid.exp_time.milli = 0;

            /*
             * Copy the information into the new structure.
             */
            for (lp2 = 0; lp2 < meStore[lp].info.result.loc_info_size; lp2++)
            {
                inData = &meStore[lp].info.result.loc_info[lp2].locator.type.event;
                outData = &info->result.loc_info[lp2].locator.type.event;
                CopyXLocator(inData,outData);
                info->result.loc_info[lp2].start_time.milli = 0;
                info->result.loc_info[lp2].start_time.time  = meStore[lp].info.result.loc_info[lp2].start_time.time;
                info->result.loc_info[lp2].duration = meStore[lp].info.result.loc_info[lp2].duration;

#ifdef ENABLE_BDL_SUPPORT
                info->result.loc_info[lp2].is_bdl = meStore[lp].info.result.loc_info[lp2].is_bdl;
                info->result.loc_info[lp2].bdl_ce_position_in_te  = meStore[lp].info.result.loc_info[lp2].bdl_ce_position_in_te;
                info->result.loc_info[lp2].bdl_content_size_msword = meStore[lp].info.result.loc_info[lp2].bdl_content_size_msword;
                info->result.loc_info[lp2].bdl_content_size_lsword = meStore[lp].info.result.loc_info[lp2].bdl_content_size_lsword;
                info->result.loc_info[lp2].bdl_content_last_transmission_time = meStore[lp].info.result.loc_info[lp2].bdl_content_last_transmission_time;
                info->result.loc_info[lp2].bdl_asset_exp_time = meStore[lp].info.result.loc_info[lp2].bdl_asset_exp_time;
#endif /* ENABLE_BDL_SUPPORT */
            }

            /* Update the number of elements */
            info->result.loc_info_size = meStore[lp].info.result.loc_info_size;

            /* Copy across the ucrid */
            info->result.ucrid_info.ucrid = meStore[lp].info.result.ucrid_info.ucrid;
            info->result.ucrid_info.exp_time.time = meStore[lp].info.result.ucrid_info.exp_time.time;
            info->result.ucrid_info.exp_time.milli = 0;


            /* Remember that the information has been sent */
            meStore[lp].sentInfo = TRUE;

            retVal = OK;

            break; /* Stop searching through the matched event store */
        }
    } /* end of for loop */

    return retVal;
}

/*******************************************************************************
 *
 *  Function Name   : CridSRSaddMatchedItem
 *  Description     : Stores matched data associated with a crid handle
 *
 *  Parameters      : matchedInfo - matched data to store
 *                  : item_handle - to store information against
 *  Changes         : N/A
 *  Returns         : OK if the data exist,
 *                    ITEM_NOT_FOUND for no matching searchID otherwise an error
 *
 ******************************************************************************/
STATUS CridSRSaddMatchedItem(CR_MATCHED_EVENT matchedInfo,
                                                              XCRIDRES_HANDLE * item_handle)
{
    STATUS retVal = NOT_OK;
    USHORT  lp = 0;
    USHORT  freeIndex = 0;
    BOOLEAN appended = FALSE;
    XULONG newItem_tag = INVALID_SEARCH_TAG;
    MATCHED_EVENT_ITEM * p_matchedItem = NULL;
    XCRID_HANDLE meHandle={0};
    XULONG meIndex = 0;
    BOOLEAN found = FALSE;
    BOOLEAN foundFreeIndex = FALSE;

    /* Pointer check */
    if (item_handle == NULL)
    {
        return retVal;
    }


    /* reset handle */
    *item_handle = EMPTY_HANDLE;

    /*
     * Need to use the crid handle to access information in the
     * matched event store. Use the searchID as the key into the
     * crid store.
     */
    for (lp = 0; (lp < MAX_UNIQUE_CRID_IDS) && (found == FALSE); lp++)
    {
#ifdef SKEVT_B_SCHEDULE
        if (cridStore[lp].searchTag == matchedInfo.searchId || matchedInfo.eventData.is_bdl == TRUE)
#else
        if (cridStore[lp].searchTag == matchedInfo.searchId)
#endif
        {
            meHandle.id = cridStore[lp].handle.id;
            meHandle.row = cridStore[lp].handle.row;
            found = TRUE;
        }
    }

    /*
     * If the handle was not found, then presume a race condition has
     * occured and discard information.
     */
    if (found == TRUE)
    {
        /*
         * Check that the item being added does not exist already.
         * If the item exist and has not been retrieved by XTV services
         * then append the information to the current information stored,
         * if MAX_LOCATORS_PER_UCRID is greater than one.
         */
        for (lp = 0; lp < MAX_MATCHING_EVENTS; lp++)
        {
            if ((meStore[lp].searchTag == INVALID_SEARCH_TAG) &&
                (foundFreeIndex == FALSE))
            {
                /* Remember the free index position */
                freeIndex = lp;
                foundFreeIndex = TRUE;
            }

            p_matchedItem = (MATCHED_EVENT_ITEM *)&meStore[lp];

             /* Check if item is in the store already & new info can be appended */
            if ((meStore[lp].handle.id == meHandle.id) &&
                (meStore[lp].handle.row == meHandle.row) &&
                (meStore[lp].sentInfo == FALSE) &&
                (MAX_LOCATORS_PER_UCRID > 1))
            {
                /*
                 * Double check that the information has not been sent, since now
                 * in a protected memory region.
                 */
                if (( meStore[lp].sentInfo == TRUE)  ||
                        (p_matchedItem->info.result.loc_info_size >= MAX_LOCATORS_PER_UCRID))
                {
                    break; /* Stop searching the store */
                }

                /* Populate XRESOLVE structure with Crid resolution info*/
                populateXresolve(&p_matchedItem->info, &(matchedInfo.eventData));

                retVal = OK;
                appended = TRUE;
                break; /* Stop searching the matching index store */
             }
        }


        /*
         * Item does not exist in the store, or has been retrieved by XTV services
         * already, therefore store the new item now if there is free space.
         */
        if ((foundFreeIndex == TRUE) && (appended == FALSE))
        {
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridSRSaddMatchedItem", "Free Index:%d",freeIndex));
            /* If there is space to store the new item then store it now. */
            newItem_tag = getSearchTag(SRS_MATCHED_EVENT, &meIndex, NULL);
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridSRSaddMatchedItem", "GetSearchTag returned:%d",newItem_tag));

            if (newItem_tag != INVALID_SEARCH_TAG)
            {
                populateXresolve(&(meStore[freeIndex].info), &(matchedInfo.eventData));
                meStore[freeIndex].handle.id = meHandle.id;
                meStore[freeIndex].handle.row = meHandle.row;
                meStore[freeIndex].searchTag = newItem_tag;

                /* Remember the new item handle */
                *item_handle = (XCRIDRES_HANDLE)newItem_tag;

                retVal = OK;
            }
        }
    }
    else
    {
        retVal = CRIDSRS_ITEM_NOT_FOUND;
    }

    return retVal;
}


/*******************************************************************************
 *
 *  Function Name   : CridSRSstoreHandle
 *  Description     : Store a new crid handle to the CRID store.
 *
 *  Parameters      : crid_handle - handle to place in store.
 *  Changes         : N/A
 *  Returns         : N/A
 *
 ******************************************************************************/
static void CridSRSstoreHandle(const XCRID_HANDLE * crid_handle)
{
    XULONG lp = 0;

    /* Find a free element to store the unique crid handle */
    for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++)
    {
        if ((cridStore[lp].handle.id == XSIGNUP_ILLEGAL_ID) &&
            (cridStore[lp].handle.row == XSIGNUP_ILLEGAL_ROW))
        {
            cridStore[lp].handle.id = crid_handle->id;
            cridStore[lp].handle.row = crid_handle->row;
            break;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name     : CridSRSexist
 *  Description       : Check if the CRID passed exists in the local store.
 *
 *  Parameters        : crid_handle to check against
 *  Changes           : N/A
 *  Returns           : True if crid is in the store, else False.
 *
 ******************************************************************************/
BOOLEAN CridSRSexist(const XCRID_HANDLE * crid_handle)
{
    XULONG lp = 0;
    BOOLEAN retVal = FALSE;

    /* Pointer check */
    if (crid_handle == NULL)
    {
        return FALSE;
    }

    /* Check for an illegal handle value */
    if ((crid_handle->id != XSIGNUP_ILLEGAL_ID) &&
        (crid_handle->row != XSIGNUP_ILLEGAL_ROW))
    {
        for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++)
        {
            if ((crid_handle->id == cridStore[lp].handle.id) &&
                (crid_handle->row == cridStore[lp].handle.row))
            {
                retVal = TRUE;
                break;
            }
        }
    }

    return retVal;
}

/*******************************************************************************
 *
 *  Function Name     : CridSRSactive
 *  Description       : Returns the state of the search request store.
 *
 *  Parameters        : N/A
 *  Changes           : N/A
 *  Returns           : True or False
 *
 ******************************************************************************/
BOOLEAN CridSRSactive(void)
{
    return srsActivated;
}

/*******************************************************************************
 *
 *  Function Name     : CridSRSactivated
 *  Description       : Mark the search request store as active.
 *
 *  Parameters        : N/A
 *  Changes           : shared data srsActivated
 *  Returns           : N/A
 *
 ******************************************************************************/
void CridSRSactivated(void)
{
    srsActivated = TRUE;
}

/*******************************************************************************
 *
 *  Function Name     : CridSRSgetCridType
 *  Description       : Returns the CRID type for a specific search ID.
 *
 *  Parameters        : CRID handle to return crid type against
 *
 *  Changes           : N/A
 *  Returns           : Returns CRID type, or CR_NOT_SET if no match found.
 *
 ******************************************************************************/
CR_SEARCH_TYPE CridSRSgetCridType( const XCRID_HANDLE * cridHandle )
{
    CR_SEARCH_TYPE cridType = CR_NOT_SET;
    XULONG lp = 0;

    /* Find the search ID requested */
    for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++)
    {
        if ((cridStore[lp].handle.id == cridHandle->id) &&
            (cridStore[lp].handle.row == cridHandle->row))
        {
            cridType = cridStore[lp].cridType;
            break;
        }
    }

    return cridType;
}

/*******************************************************************************
 *
 *  Function Name     : CridSRSgetSearchID
 *  Description       : Returns the search ID for a specific crid handle.
 *
 *  Parameters        : CRID handle to return search ID against
 *
 *  Changes           : N/A
 *  Returns           : Returns search ID else 0.
 *
 ******************************************************************************/
CR_SEARCH_ID CridSRSgetSearchID( const XCRID_HANDLE * cridHandle )
{
    UBYTE lp = 0;

    /* Normal pointer defensive check */
    if (cridHandle == NULL)
    {
        return EMPTY_ID;
    }

    /* Find the search ID requested */
    for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++)
    {
        if ((cridHandle->id  == cridStore[lp].handle.id) &&
            (cridHandle->row == cridStore[lp].handle.row))
        {
            return (CR_SEARCH_ID)cridStore[lp].searchTag;
        }
    }

    return EMPTY_ID;
}

/******************************************************************************
 * Local function definitions
 ******************************************************************************/

/*****************************************************************************
 *
 *  Function Name   : getSearchTag
 *  Description        : Returns a search tag to a CRID search
 *                            or a matched event item.
 *
 *  Parameters      : eventTag - type of memory tag being requested
 *                        : cridHandle - crid handle to use as match, when eventTag
 *                        : is a SRS_SEARCH_ITEM.
 *  Changes         : N/A
 *  Returns         : Returns a search tag to a CRID search/Matched Event item or
 *                        INVALID_SEARCH_TAG when no items are present
 *
 ****************************************************************************/
static XULONG getSearchTag(SRS_MEMORY_TAG eventTag,
                                                  XULONG * arrayIndex,
                                                  XCRID_HANDLE * cridHandle)
{
    XULONG freeIndex = 0;
    BOOLEAN found = FALSE;
    /* set default varaibles to point to the cridStore */
    XUSHORT maxArraySz = MAX_UNIQUE_CRID_IDS;
    UNIQUE_SEARCH_HANDLE* p_cridstore = &cridStore[0];
    MATCHED_EVENT_STORE*  p_mestore = &meStore[0];


    /*
     * Reset variables to the right storage structure,
     * by default pointing to the cridStore.
     */
    if (eventTag == SRS_MATCHED_EVENT)
    {
        maxArraySz = MAX_MATCHING_EVENTS;
    }

    /* Set arrayIndex to out of range value */
    *arrayIndex = maxArraySz;

    /* Find a free index to use */
    for (freeIndex = 0; (freeIndex < maxArraySz) && !found; freeIndex++)
    {
        /*
         * If the event tag is SRS_SEARCH_ITEM, then use the cridHandle
         * to find the store index to use.
         */
        if (eventTag == SRS_SEARCH_ITEM && freeIndex < MAX_UNIQUE_CRID_IDS)
        {
            if ((p_cridstore[freeIndex].handle.id == cridHandle->id) &&
                (p_cridstore[freeIndex].handle.row == cridHandle->row))
            {
                found = TRUE;
            }
        }
        else
        {
            /* Find an empty matched event index */
            if (p_mestore[freeIndex].searchTag == INVALID_SEARCH_TAG)
            {
                found = TRUE;
            }
        }
    }

    if (found == TRUE)
    {
        freeIndex--;

        /* Remember the index into the array */
        *arrayIndex = freeIndex;

        return (freeIndex);
    }
    return INVALID_SEARCH_TAG;
}

/*****************************************************************************
 *
 *  Function Name     : populateXresolve
 *  Description       : Populates the contents of an XRESOLVE struture based on
 *                    : matched event data.
 *
 *  Parameters        : xresolveInfo - structure to populate
 *                    : eventData -  event data containing mathed information
 *  Changes           : N/A
 *  Returns           : N/A
 *
 ****************************************************************************/
static void populateXresolve(XRESOLVE_INFO * xResolveInfo,
                                                  const CR_EVENT_DATA * eventData)

{
    MW_EVENT_REF mw_event_ref;
    XCONTENT_INFO * content_info = NULL;
    XCRID_INFO * crid_info = NULL;
    XUSHORT locIndex = 0;

    content_info = &xResolveInfo->result;
    crid_info = &xResolveInfo->crid;

    /* Update CRID info */
    crid_info->exp_time.time = 0;
    crid_info->exp_time.milli = 0;

    locIndex = content_info->loc_info_size;

    /* Check that array dimension has not been exceeded */
    if (locIndex < MAX_LOCATORS_PER_UCRID)
    {
        /* Make MW_EVENT_REF */
        mw_event_ref.original_network_id = eventData->original_network_id;
        mw_event_ref.transport_stream_id = eventData->transport_stream_id;
        mw_event_ref.service_id = eventData->service_id;
        mw_event_ref.event_id = eventData->event_id;

        (void)XMW_LOCATOR_MakeEvent(XTRUE, mw_event_ref, &content_info->loc_info[locIndex].locator);

        content_info->loc_info[locIndex].start_time.milli = 0;
        content_info->loc_info[locIndex].start_time.time = eventData->start_time.time;
        content_info->loc_info[locIndex].duration = eventData->duration * MILLISECS_PER_SEC;

        /* Store the ucrid */
        content_info->ucrid_info.ucrid = eventData->ucrid;
        content_info->ucrid_info.exp_time.time = eventData->upid_exp_time.time;
        content_info->ucrid_info.exp_time.milli = 0;

        crid_info->exp_time.time = eventData->exp_time.time;

#ifdef ENABLE_BDL_SUPPORT
        /* Assign the BDL data to content locator info */
        content_info->loc_info[locIndex].is_bdl = eventData->is_bdl;
        content_info->loc_info[locIndex].bdl_ce_position_in_te = eventData->bdl_ce_position_in_te;
        content_info->loc_info[locIndex].bdl_content_last_transmission_time = eventData->bdl_content_last_transmission_time;
        content_info->loc_info[locIndex].bdl_content_size_msword = eventData->bdl_content_size_msword;
        content_info->loc_info[locIndex].bdl_content_size_lsword = eventData->bdl_content_size_lsword;
        content_info->loc_info[locIndex].bdl_asset_exp_time = eventData->bdl_asset_exp_time;		

        BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"populateXresolve", "BDL Info EV:%d,SR:%d,TS:%d is bdl %d ce pos in te %d ltt %x ce size msw %u ce size lsw %u asset exp time %x",
                                                  eventData->event_id,
                                                  eventData->service_id,
                                                  eventData->transport_stream_id,
                                                  eventData->is_bdl,
                                                  eventData->bdl_ce_position_in_te,
                                                  eventData->bdl_content_last_transmission_time,
                                                  eventData->bdl_content_size_msword,
                                                  eventData->bdl_content_size_lsword, 
                                                  eventData->bdl_asset_exp_time));
#endif

        /* Increment the count of the number of locator information */
        ++content_info->loc_info_size;
    }
}


/****************************************************************************
 *  Function Name : CopyXLocator
 *  Description   : Copies one XLocator type variable to another
 *  Parameters    : IN: ptr to event_ref_1
 *                         OUT: ptr to  event_ref_2
 *  Changes       : event_ref_2
 *
 *  Returns       : OUT parameter
 ******************************************************************************/
static void CopyXLocator(XLOCATOR_EVENT *event_ref_1, XLOCATOR_EVENT *event_ref_2)
{
    event_ref_2->tag = event_ref_1->tag;
    event_ref_2->event_id[0] = event_ref_1->event_id[0];
    event_ref_2->event_id[1] = event_ref_1->event_id[1];
    event_ref_2->service_id[0] = event_ref_1->service_id[0];
    event_ref_2->service_id[1] = event_ref_1->service_id[1];
    event_ref_2->original_network_id[0] = event_ref_1->original_network_id[0];
    event_ref_2->original_network_id[1] = event_ref_1->original_network_id[1];
    event_ref_2->transport_stream_id[0] = event_ref_1->transport_stream_id[0];
    event_ref_2->transport_stream_id[1] = event_ref_1->transport_stream_id[1];
}

/****************************************************************************
 *  Function Name : InitialiseStores
 *  Description      : Initialises crid store and matching event store
 *  Parameters     : IN:
 *                          OUT:
 *  Changes          : cridStore, meStore
 *
 *  Returns           : None
 ******************************************************************************/

void InitialiseStores(void)
{
    USHORT  lp =0;

       /*Initialise CridStore & MeStore*/
    for(lp =0; lp < MAX_UNIQUE_CRID_IDS ; lp++)
    {
        cridStore[lp].searchTag = INVALID_SEARCH_TAG;
        cridStore[lp].crid_id = INVALID_CRID;
        cridStore[lp].cridType = CR_NOT_SET;

    }
    for(lp =0; lp < MAX_MATCHING_EVENTS; lp++)
    {
        meStore[lp].searchTag = INVALID_SEARCH_TAG;
    }

    for(lp =0; lp < MAX_PENDING_HANDLES; lp++)
    {
        outStandingHandles[lp] = EMPTY_HANDLE;
    }

}

#ifdef XPUSH_USED
/*******************************************************************************
 *
 *  Function Name     : CheckIfPushCridRegistered
 *  Description       :
 *  Parameters        :
 *  Changes           :
 *  Returns           :
 ******************************************************************************/
BOOLEAN CheckIfPushCridRegistered(XULONG push_id)
{
   XULONG lp = 0;
   BOOLEAN retVal = FALSE;

   for (lp = 0; lp < MAX_UNIQUE_CRID_IDS; lp++)
   {
    if ((push_id == cridStore[lp].crid_id) &&
        ( CR_P_CRID == cridStore[lp].cridType))
    {
        PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfPushCridRegistered", "PUSH CRID :%d Already registerd by PSC ",push_id));
        retVal = TRUE;
        break;
    }
   }

   if (retVal == (BOOLEAN)FALSE)
   {
       PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfPushCridRegistered", "PUSH CRID :%d not registerd by PSC ",push_id));
   }

   PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfPushCridRegistered", "Returns %d",retVal));
   return retVal;
}
#endif


