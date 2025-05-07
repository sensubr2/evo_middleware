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
 *  Project Name        : XTV
 *  Task/Module Name    :
 *  File Name           : crimain.c
 *  Author              : NDS
 *  Creation Date       :
 *
 *  Description         : Defines function handlers for the CRID interface task
 *                      :
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *
 *  $Revision:   1.3  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:14:06  $
 *
 ******************************************************************************/

/* ANSI includes */
#include <string.h>         /* memcpy, strlen, etc. */
#ifdef ENABLE_UNIFIED_PLANNER_XPUSH
#include <stdint.h>
#include <stdbool.h>
#endif
/* General includes */
#include "ucos.h"           /* OS API */
#include "xtvtypes.h"       /* common XTV types */

/* API includes */
#include "apitype.h"        /* for STATUS */
#include "apidbm.h"
#include "apirtc.h"         /* for THANDLE */
#include "api_cmm.h"   /*Needed for crcommon.h*/
#include "apievent.h"       /* for EV_XTV_PUSH_CRID */
#include "apixdbg.h"
#ifdef ENABLE_UNIFIED_PLANNER_XPUSH
#include "apippm.h"
#endif
/* Intermodule includes */
#include "tv_core.h"        /* Needed by Xpush_types.h  & apixtv.h */
#include "rtc.h"            /* Timer API's */
#include "xpush_types.h"    /* Needed for crievent.h */
#include "coretask.h"
#include "cmi_cmm.h"        /* MEMORY_TAG definition  */
#include "ca_core.h"        /* Core API prototypes */
#include "crcommon.h"       /* CRID common types */
#include "crmatch.h"
#include "crievent.h"       /* Supported task events */
#include "cridres.h"
#include "cridsrs.h"        /* CRID Search store API */
#include "crimain.h"
#include "coredbg.h"
#ifdef SKEVT_B_SCHEDULE
#include "asp_init.h"
#include "asp_cfg.h"
#endif

/* local constants, not macros */

/* local enumerations */

/* local structs / unions etc. */

/* local data created */


extern OS_EVENT * CRI_EV_QUEUE;
static ULONG  delayPostingTmrID = INVALID_TIMER_ID;
static BOOLEAN handlesStored = FALSE;
static XULONG clientDataHandle;
XCRIDRES_HANDLE outStandingHandles[MAX_PENDING_HANDLES];
static XUSHORT  pendingHandleCnt;

/* public function prototypes */

/* local function prototypes */
static void StoreHandle( const XULONG item_handle );
static void PostOutStandingHandles( void );
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
static BOOLEAN CompareCRIDHandle(CRI_NODE *src, CRI_NODE* dest);
static BOOLEAN CridListEmpty(void);
static STATUS CridInsertCridHandleToList(CRI_PL_ADD_CRID *pl_add_crid);
static void CridStoreLastPostedNode(void);
static CRI_NODE *CridGetHeadCRINode(void);
static void CridSetHeadCRINode(CRI_NODE *cri_node);
static STATUS CridDeleteCRINodeFromList(XCRID_HANDLE *crid_handle);
static void CridRetrieveDeleteCridHandle(CRI_PL_DELETE_CRID * crid,XCRID_HANDLE *crid_handle);
static STATUS CridDeleteCRINodeFromLinkedList(XCRID_HANDLE *crid_handle);
static CRI_NODE *GetCridLastPostedCRINode(void);
static void SetCridLastPostedCRINode(CRI_NODE *crid_node);
static CRI_NODE *head_CRI_NODE = NULL;
static CRI_NODE *last_posted_CRI_NODE = NULL;
#endif

/* local macros */
#define TWO_SECONDS           (2*TIMER_TICKS_PER_SEC)

/*****************************************************************************
 *    Public Functions
 ****************************************************************************/


/* CRS event Q full issue */
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
STATUS CridActionNextEvent(void *payload)
{

    CRI_NODE *last_sent_node = GetCridLastPostedCRINode();
    CRI_NODE *head_node = CridGetHeadCRINode();
    CRI_NODE *temp_node = head_node;
    CR_SEARCH_ID search_id = 0;
    STATUS ret_status = NOT_OK;

    payload = payload;

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionNextEvent", "ENTRY"));

    /*Compare the nodes before deleting it from the Linked list */
    if (last_sent_node != NULL)
    {
        while (temp_node != NULL)
        {
            if (TRUE == CompareCRIDHandle(last_sent_node, temp_node))
            {
                CridDeleteCRINodeFromLinkedList(&temp_node->handle);
                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionNextEvent", "Deleting from Linked List Crid ID [%d] and id [%d] row [%d]", temp_node->crid_id,
                                                                                                            temp_node->handle.id, temp_node->handle.row));
                break;
            }

            temp_node = temp_node->next;
        }
    }

    /* Get the Updated Head Node after deletion of node from the linked list*/
    head_node = CridGetHeadCRINode();

    /*If any more left in the linked list after deletion then trigger immediate search and keep track of the
    last posted node*/
    if (head_node != NULL)
    {
        ret_status = GetSearchTagByCridHandle(head_node, &search_id);

        if (OK == ret_status)
        {
            CrsDoImmediateSearch(search_id ,CRI_TASK);

            CridStoreLastPostedNode();
        }
    }
    else
    {
        /*Set the Last posted node to NULL as there are no more available in the linked list */
        SetCridLastPostedCRINode(NULL);

        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionNextEvent", "NO MORE IN LINKED LIST"));
    }

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionNextEvent", "EXIT"));

    return OK;
}

static BOOLEAN CompareCRIDHandle(CRI_NODE *src, CRI_NODE* dest)
{
	return (((src->handle.id == dest->handle.id) && (src->handle.row == dest->handle.row)) ?
		   TRUE:FALSE);
}

/*****************************************************************************
 *
 *  Function Name   : CridActionAddCRIDToList
 *  Description     : Stores a new CRID request
 *
 *  Parameters      : payload - containing new CRID string
 *  Changes         : N/A
 *  Returns         : N/A
 *
 ****************************************************************************/
STATUS CridActionAddCRIDToList(void *payload)
{
	STATUS status = NOT_OK;
	CR_SEARCH_ID search_id = 0;


	/*If the Linked List is empty then trigger the immediate search and then add the crid info to the linked list and keep track of the
	   last posted node*/
	if( ( TRUE == CridListEmpty() ) )
	{
		if( OK == CridActionAddCRID(payload))
		{
			status = OK;

			CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionAddCRIDToList", "NEW ENTRY TO THE LIST crid id [%d] and id [%d] row [%d]",
															((CRI_PL_ADD_CRID *)payload)->crid_id, ((CRI_PL_ADD_CRID *)payload)->cridHandle.id,((CRI_PL_ADD_CRID *)payload)->cridHandle.row));
			CridInsertCridHandleToList((CRI_PL_ADD_CRID *)payload);

			CridStoreLastPostedNode();
		}
	}
	else
	{
		/*If the linked list is not empty then add to the crid store and then insert to the linked list so that it can be later posted to CRS*/

		status = CridSRSinsert((CRI_PL_ADD_CRID *)payload, &search_id);

		if (status == OK)
		{
		    status = CridInsertCridHandleToList((CRI_PL_ADD_CRID *)payload);
		}
		CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionAddCRIDToList", "APPENDING TO THE LIST crid id [%d] and id[%d] row [%d]",
															((CRI_PL_ADD_CRID *)payload)->crid_id, ((CRI_PL_ADD_CRID *)payload)->cridHandle.id, ((CRI_PL_ADD_CRID *)payload)->cridHandle.row));
	}
	return status;
}


static BOOLEAN CridListEmpty(void)
{
	return (NULL == CridGetHeadCRINode())? TRUE:FALSE;
}

static STATUS CridInsertCridHandleToList(CRI_PL_ADD_CRID *pl_add_crid)
{
	CRI_NODE *temp_node = CridGetHeadCRINode();
	CRI_NODE *new_node = (CRI_NODE *)PseudoMalloc(sizeof(CRI_NODE));
	STATUS status = NOT_OK;

	if(NULL != new_node)
	{
		new_node->handle.id = pl_add_crid->cridHandle.id;
		new_node->handle.row = pl_add_crid->cridHandle.row;
		new_node->crid_id = pl_add_crid->crid_id;
		new_node->cridType = pl_add_crid->cridType;
		new_node->next = NULL;

		if (NULL == temp_node)
		{
			CridSetHeadCRINode(new_node);
		}
		else
		{
			while(NULL != temp_node->next)
			{
				temp_node = temp_node->next;
			}
			temp_node->next = new_node;
		}

		status = OK;
	}
	else
	{
		CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridInsertCridHandleToList", "Check Memory"));
	}
	return status;
}

static void CridStoreLastPostedNode(void)
{
	SetCridLastPostedCRINode(CridGetHeadCRINode());
}

static CRI_NODE *CridGetHeadCRINode(void)
{
	return head_CRI_NODE;
}

static void CridSetHeadCRINode(CRI_NODE *cri_node)
{
	head_CRI_NODE = cri_node;
}

STATUS CridActionDeleteCRIDFromList(void *payload)
{
    XCRID_HANDLE crid_handle = {0};
    STATUS status = NOT_OK;
    CR_SEARCH_ID searchId = 0;

    /* If the Linked List is Empty then remove it from the crid store and then post an event to CRS task to remove the search */
    if( ( TRUE == CridListEmpty() ) )
    {
        CridActionDeleteCRID(payload);

        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionDeleteCRIDFromList", "DELETING FROM CRID STORE ID  [%d] ROW [%d]",
        ((CRI_PL_DELETE_CRID *)payload)->cridHandle.id,
        ((CRI_PL_DELETE_CRID *)payload)->cridHandle.row ));
    }
    else
    {
        CridRetrieveDeleteCridHandle((CRI_PL_DELETE_CRID *)payload,&crid_handle);

        status = CridDeleteCRINodeFromList(&crid_handle);

        /* If the Node is deleted only from the linked list then only delete it from the Crid Store
        else if the immediate search has already been initated for the crid id then
        remove it from the crid store and send an event to crs task to remove the search elements */

        if (status == OK)
        {
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionDeleteCRIDFromList", "Erasing FROM CRID STORE ID  [%d] ROW [%d]",
                 ((CRI_PL_DELETE_CRID *)payload)->cridHandle.id,
                 ((CRI_PL_DELETE_CRID *)payload)->cridHandle.row ));

            CridSRSerase( (CRI_PL_DELETE_CRID * )payload, &searchId );

        }
        else
        {
            CridActionDeleteCRID(payload);
        }

        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionDeleteCRIDFromList", "DELETING  id [%d] ROW [%d] status [%d]",
                                    ((CRI_PL_DELETE_CRID *)payload)->cridHandle.id,
                                    ((CRI_PL_DELETE_CRID *)payload)->cridHandle.row,
                                     status));
    }

    return OK;
}

static STATUS CridDeleteCRINodeFromList(XCRID_HANDLE *crid_handle)
{

	CRI_NODE *temp_node = CridGetHeadCRINode();
	CRI_NODE *prev_node = NULL;
	STATUS status = NOT_OK;

	while(NULL != temp_node)
	{
		if( (temp_node->handle.row == crid_handle->row) &&
			(temp_node->handle.id == crid_handle->id) )
		{
			/*If the node to be deleted is already posted to the CRS Task then do not delete it from the linked list
			    as it will be removed once the next event is triggered from CRS*/
			if(temp_node != GetCridLastPostedCRINode())
			{
				if (prev_node != NULL)
				{
					prev_node->next = temp_node->next;
					PseudoFree(temp_node);
					status = OK;
					break;
				}
			}
		}
		prev_node = temp_node;
		temp_node = temp_node->next;
	}

	return status;
}

static void CridRetrieveDeleteCridHandle(CRI_PL_DELETE_CRID * crid,XCRID_HANDLE *crid_handle)
{
	crid_handle->id = crid->cridHandle.id;
	crid_handle->row = crid->cridHandle.row;
}


static STATUS CridDeleteCRINodeFromLinkedList(XCRID_HANDLE *crid_handle)
{
    CRI_NODE *temp_node = CridGetHeadCRINode();
    CRI_NODE *prev_node = NULL;
    STATUS status = NOT_OK;

    while(NULL != temp_node)
    {
        status = OK;

        if( (temp_node->handle.row == crid_handle->row) &&
        (temp_node->handle.id == crid_handle->id) )
        {
            /* if we have to delete the first node then we need to update the Head Pointer*/
            if (prev_node == NULL)
            {
                CridSetHeadCRINode(temp_node->next);

                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridDeleteCRINodeFromLinkedList", "DELETING 1st Node crid id [%d] and handle id [%d] row [%d]",
                temp_node->crid_id, temp_node->handle.id, temp_node->handle.row));
            }
            else
            {
                prev_node->next = temp_node->next;
            }

            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridDeleteCRINodeFromLinkedList", "DELETED Node crid id [%d] and handle id [%d] row [%d]",
            temp_node->crid_id, temp_node->handle.id, temp_node->handle.row));

            PseudoFree(temp_node);

            break;
        }
        prev_node = temp_node;
        temp_node = temp_node->next;
    }

    return status;
}

static CRI_NODE *GetCridLastPostedCRINode(void)
{
	return last_posted_CRI_NODE;
}

static void SetCridLastPostedCRINode(CRI_NODE *crid_node)
{
	last_posted_CRI_NODE = crid_node;
}

/* CRS event Q full issue */
#endif

/*****************************************************************************
 *
 *  Function Name   : CridActionAddCRID
 *  Description     : Stores a new CRID request
 *
 *  Parameters      : payload - containing new CRID string
 *  Changes         : N/A
 *  Returns         : N/A
 *
 ****************************************************************************/
STATUS CridActionAddCRID(void *payload)
{
    CR_SEARCH_ID searchId = 0;
#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
    SRS_REQUEST_ITEM requestItem;
#endif
#if defined (SKEVT_B_SCHEDULE)
    uint32_t pld = 0;
#endif


    /*
     * Inform the search task of the new search ID if the addition was
     * successsful. Ignore failures to post new searchID as it will be
     * picked up during the periodic search.
     */
    if (CridSRSinsert( (CRI_PL_ADD_CRID * )payload , &searchId ) == OK)
    {
#if defined (ENABLE_MHSI_SUPPORT)
        CridSRSfind(searchId,&requestItem);
        if (CR_S_CRID == requestItem.type)
        {
            /*trigger immediate search for the crid*/
            (void)CrsDoImmediateSearch( searchId, CRI_TASK);
        }
#ifdef XPUSH_USED
        else if (CR_P_CRID == requestItem.type)
        {
            /*trigger push search for the crid*/
            CrsDoPushEventSearch(searchId, CRI_TASK);
        }
#endif
#else
        /*trigger immediate search for the crid*/
        (void)CrsDoImmediateSearch( searchId, CRI_TASK);
#endif

#if defined (SKEVT_B_SCHEDULE)
        CridSRSfind(searchId,&requestItem);
        if (CR_P_CRID == requestItem.type)
        {
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionAddCRID", "Posting ASP_EV_PUSH_CRID_ADDED to ASP Task"));
            /* Posting the Push Crid added / signup done event to ASP Task, payload is not required so it is a dummy paylod */
            ASP_PostEvent(ASP_EV_PUSH_CRID_ADDED, (void *)&pld, sizeof(pld));
        }
#endif
    }
    else
    {
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionAddCRID", "CridSRSinsert Failed"));
    }

    return OK;
}

/*****************************************************************************
 *
 *  Function Name   : CridActionDeleteCRID
 *  Description     : Delete a specific CRID request.
 *
 *  Parameters      : payload - containing CRID ID to remove
 *  Changes         : N/A
 *  Returns         : OK
 *
 ****************************************************************************/
STATUS CridActionDeleteCRID(void *payload)
{
    CR_SEARCH_ID searchId = 0;

    /*
     * Inform the CRID search engine that this searchID is nolonger valid.
     * Ignore failure to notify search task, as the search task will be
     * notified again if matched event is received for a deleted searchId.
     */
     if (CridSRSerase( (CRI_PL_DELETE_CRID * )payload, &searchId ) == OK)
     {
         (void)CrsRemoveSearch( searchId, CRI_TASK);
     }

     return OK;
}

/*****************************************************************************
 *
 *  Function Name   : CridActionReleaseHndl
 *  Description     : Delete a specific matched CRID result.
 *
 *  Parameters      : payload - containing CRID Result Handle to remove
 *  Changes         : N/A
 *  Returns         : OK
 *
 ****************************************************************************/
STATUS CridActionReleaseHndl(void *payload)
{

CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionReleaseHndl", "Hndl:%d", ((CRI_PL_RELEASE_HNDL * )payload)->cridResultHndl));

    /* Release the match event result */
    CridSRSreleaseResult(((CRI_PL_RELEASE_HNDL * )payload)->cridResultHndl);

    return OK;
}

/*****************************************************************************
 *
 *  Function Name   : CridActionMatchedID
 *  Description     : Stores matched programme information for a CRID request.
 *
 *  Parameters      : payload - containing matched programme information
 *  Changes         : N/A
 *  Returns         : OK
 *
 ****************************************************************************/
STATUS CridActionMatchedID(void *payload)
{
    STATUS retVal = NOT_OK;
#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
    CR_MATCHING_EVENT_STORE_ITEM *matched_ev_list = NULL;
    SHORT me_index = 0;
    CR_MATCHED_EVENT matchedInfo;
    USHORT max_matching_events =0;
#else
    CR_MATCHED_EVENT_LIST_ITEM * p_eventList = NULL;
    MEMORY_TAG nxtEventTag = NULL;
    MEMORY_TAG prvEventTag = NULL;
#endif
    XSTATUS xRetVal = XSTATUS_ERROR;
    XCRIDRES_HANDLE item_handle = 0;
    XUSHORT lpCnt = 0;

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionMatchedID", "  "));
    /*
     * Post any previous stored handles before generating new ones, as long
     * as the delay posting timer is not running.
     */
    if ((handlesStored == TRUE) && (delayPostingTmrID == INVALID_TIMER_ID))
    {
        PostOutStandingHandles();
    }


#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
    matched_ev_list = (CR_MATCHING_EVENT_STORE_ITEM *)((CRI_PL_MATCH_ID *) payload)->matchIdTag;

    max_matching_events = GetMaxMatchingEventsInStore();

    for (me_index = 0; me_index < max_matching_events; me_index ++)
    {
#if defined (ENABLE_MHSI_SUPPORT)
        if ((FALSE == matched_ev_list[me_index].bsent_to_cri) && (TRUE == matched_ev_list[me_index].used))
#else
        if ((TRUE == matched_ev_list[me_index].used))
#endif
        {
                matchedInfo.eventData = matched_ev_list[me_index].event_data;
                matchedInfo.searchId = matched_ev_list[me_index].search_id;

                retVal = CridSRSaddMatchedItem( matchedInfo, &item_handle);

#if defined (ENABLE_MHSI_SUPPORT)
                UpdateMatchingEventStateInStore(me_index, TRUE);
#endif
               CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionMatchedID",
                            "Service Id: %u - Event Id: %u - Ucrid:%u - StartTime:%u Handle = %d",
                                matched_ev_list[me_index].event_data.service_id,
                                matched_ev_list[me_index].event_data.event_id,
                                matched_ev_list[me_index].event_data.ucrid,
                                matched_ev_list[me_index].event_data.start_time.time, item_handle));


             /* Keep account of the number of matched events */
                ++lpCnt;

                if (retVal == OK)
                {
                    xRetVal = CRIDRES_CB_ResultAvailable( clientDataHandle, item_handle );
                    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionMatchedID", "Handle:%u - Retval:%d ",  item_handle,xRetVal));

                    /*
                      * If XTV Services queue is full then store the handle
                      * and start a guard timer to post the handle later on.
                      */
                    if (xRetVal == E_CRIDRES_QUE_IS_FULL)
                    {
                        StoreHandle( item_handle );

                        /* Start a guard timer if its NOT running */
                        if (delayPostingTmrID == INVALID_TIMER_ID)
                        {
                            (void)TimerSetTimerEx(&delayPostingTmrID, TWO_SECONDS,
                                    CRI_EV_QUEUE, CRI_TASK, CRI_TASK, CRI_EV_POST_MATCHES);
                        }
                    }
                    else if (xRetVal != XSTATUS_OK)
                    {
                        /*
                        * Notification to XTV services failed, therefore release
                        * data handle since the information will never be requested,
                        * unless performing flow control.
                        */
                        CridSRSreleaseResult( item_handle );
                    }
                }
                else if (retVal == CRIDSRS_ITEM_NOT_FOUND)
                {
                    /*
                     * Inform the appropriate task that the search Id is nolonger
                     * valid.
                     */
                    if ( ((CRI_PL_MATCH_ID *) payload)->origTaskId == CRS_TASK )
                    {
                        (void)CrsRemoveSearch( matched_ev_list->search_id,
                                                CRI_TASK);
                    }
                }
            }
        }
#else
     /* If this is a new matched event, then inform XTV services of the
     * new info. The payload could be a linked list of matched events.
     *
     * This reduces the amount of processing time the interface task needs
     * to use.
     */
    nxtEventTag =  ((CRI_PL_MATCH_ID *) payload)->matchIdTag;

    do
    {
        /* Get the matched event if there is one */
        if (nxtEventTag != NULL)
        {
            if (CMIMemoryLock(nxtEventTag, (void **)&p_eventList) != OK)
            {
                /* Lost the link list !!!!*/
                CMIMemoryRelease(&nxtEventTag);
                p_eventList = NULL;
            }
            else
            {

             retVal = CridSRSaddMatchedItem( p_eventList->matchedEvent,
                                                    &item_handle);

               CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionMatchedID", "Service Id: %u - Event Id: %u - Ucrid:%u - StartTime:%u Handle = %d",
                                           p_eventList->matchedEvent.eventData.service_id,
                                                    p_eventList->matchedEvent.eventData.event_id,
                                                    p_eventList->matchedEvent.eventData.ucrid,
                                                    p_eventList->matchedEvent.eventData.start_time.time, item_handle));


             /* Keep account of the number of matched events */
                ++lpCnt;

                if (retVal == OK)
                {
              xRetVal = CRIDRES_CB_ResultAvailable( clientDataHandle,
                                                            item_handle );
              CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionMatchedID", "Handle:%u - Retval:%d ",  item_handle,xRetVal));

                    /*
                      * If XTV Services queue is full then store the handle
                      * and start a guard timer to post the handle later on.
                      */
                    if (xRetVal == E_CRIDRES_QUE_IS_FULL)
                    {
                        StoreHandle( item_handle );

                        /* Start a guard timer if its NOT running */
                        if (delayPostingTmrID == INVALID_TIMER_ID)
                        {
                            (void)TimerSetTimerEx(&delayPostingTmrID, TWO_SECONDS,
                                    CRI_EV_QUEUE, CRI_TASK, CRI_TASK, CRI_EV_POST_MATCHES);
                        }
              }
              else if (xRetVal != XSTATUS_OK)
              {
               /*
                          * Notification to XTV services failed, therefore release
                          * data handle since the information will never be requested,
                          * unless performing flow control.
                          */
                  CridSRSreleaseResult( item_handle );
              }
                }
                else if (retVal == CRIDSRS_ITEM_NOT_FOUND)
                {
                    /*
                     * Inform the appropriate task that the search Id is nolonger
                     * valid.
                     */
                    if ( ((CRI_PL_MATCH_ID *) payload)->origTaskId == CRS_TASK )
                    {
                        (void)CrsRemoveSearch( p_eventList->matchedEvent.searchId,
                                                CRI_TASK);
                    }
                }

                 /*
                 * Release the memory tag as the item has been processed.
                 */
                prvEventTag = nxtEventTag;
                nxtEventTag = p_eventList->nextMatchedEvent;
                (void)CMIMemoryUnlock(prvEventTag);
                CMIMemoryRelease(&prvEventTag);
            }
        }
        else
        {
            /* end of matched events */
            p_eventList = NULL;
        }
    } while( p_eventList != NULL );

#endif /*ENABLE_MHSI_SUPPORT*/

    return OK;
}

/*****************************************************************************
 *
 *  Function Name     : CridActionSearchInit
 *  Description       : Inform XTV services that the 310 interface is active
 *
 *  Parameters        : payload - not used
 *  Changes           : N/A
 *  Returns           : OK
 *
 ****************************************************************************/
 STATUS CridActionSearchInit(void *payload)
{
    XULONG client_handle = 0;

    /*NOTUSED*/
    payload = payload;

    /*
     * The search task has initialised, notify XTV services that the
     * CRID interface is active and mark the search request store as
     * activated.
     */
    CridSRSactivated();


    /*
     * XTV services should genarate all appropriate failures if it
     * failed to initialised.
     */
    (void)CRIDRES_CB_Initlized( &client_handle );

    /* remember the client handle */
    clientDataHandle = client_handle;

    return OK;
}
#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
/*****************************************************************************
 *
 *  Function Name   : CridActionStorePushCRID
 *  Description     : Stores a push crid, until information is retrieved by
 *                  : the EPG.
 *
 *  Parameters      : payload - contains push crid information
 *  Changes         : N/A
 *  Returns         : OK
 *
 ****************************************************************************/
STATUS CridActionStorePushCRID(void * payload)
{
    PL_NEW_PUSH_CRID pushPayload;
    STATUS rtn = OK;
#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
    CR_PUSHCRID_STORE_ITEM  *pushcrid_store = NULL;
    USHORT idx = 0;
#else
    MEMORY_TAG nwPushCrid = NULL;
    MEMORY_TAG oldPushTag = NULL ;
    CR_PUSHCRID_LIST_ITEM * p_listItem = NULL;
#endif

#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
    pushcrid_store = ((CRI_PL_PUSH_CRID *)payload)->pushCridTag;

    for (idx = 0; idx < MAX_PUSHCRIDS; idx++)
    {
        if (pushcrid_store[idx].used == TRUE)
        {
            pushPayload.event_ref.event_id = pushcrid_store[idx].dvb_event_ref.event_id;
            pushPayload.event_ref.service_id = pushcrid_store[idx].dvb_event_ref.service_id;
            pushPayload.event_ref.transport_stream_id = pushcrid_store[idx].dvb_event_ref.transport_stream_id;
            pushPayload.event_ref.original_network_id = pushcrid_store[idx].dvb_event_ref.original_network_id;
            pushPayload.push_id = pushcrid_store[idx].push_crid;
            pushPayload.exp_date = pushcrid_store[idx].exp_time.time;

            rtn = CORE_PostApplicationEvent(EV_NEW_PUSH_CRID, &pushPayload,
                                                    sizeof(PL_NEW_PUSH_CRID));

#ifdef ENABLE_UNIFIED_PLANNER_XPUSH 
            if (PPM_API_STATUS_OK !=
                PPM_API_PostExtEvent(EV_NEW_PUSH_CRID, &pushPayload, sizeof(PL_NEW_PUSH_CRID)))
            {
                PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionStorePushCRID",
                          "PPM_API_PostExtEvent Failed"));
            }
#endif

            /* If informing the EPG failed, then release information held. */
            if (rtn != OK)
            {
                PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionStorePushCRID",
                          "EV_NEW_PUSH_EVENT Post Failed.Remove it from List"));
                /*
                 * Remove the Push Crid from the List maintained so that
                 * its posted again in the next Search Cycle
                 */
                RemovePushCridFromStore(pushPayload.push_id);
            }
        }
    }
#else
    nwPushCrid = ((CRI_PL_PUSH_CRID *)payload)->pushCridTag;
    /*
     * Sequence through the list storing all new push crid
     */
    while (nwPushCrid != NULL)
    {
        if (CMIMemoryLock(nwPushCrid, (void **)&p_listItem) != OK)
        {
            /* Lost the link list !!!!*/
            (void)CMIMemoryRelease(&nwPushCrid);
                     PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionStorePushCRID", "ERROR Memory Tag Lost.No Push Event posts"));
            nwPushCrid = NULL;
        }
        else
        {
            /* Remember the current link position */
            oldPushTag = nwPushCrid;
            /*
            * Inform the EPG of the PUSH CRID handle, size of the PUSH CRID string
            * and the channelObjectId the PUSH CRID was found on.
            */
            pushPayload.event_ref.event_id = p_listItem->pushCridData.push_event_data.event_id;
            pushPayload.event_ref.service_id = p_listItem->pushCridData.push_event_data.service_id;
            pushPayload.event_ref.transport_stream_id = p_listItem->pushCridData.push_event_data.transport_stream_id;
            pushPayload.event_ref.original_network_id = p_listItem->pushCridData.push_event_data.original_network_id;
            pushPayload.push_id = p_listItem->pushCridData.push_event_data.push_id;
            pushPayload.exp_date = p_listItem->pushCridData.push_event_data.exp_time.time;

            PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionStorePushCRID",
                      "EV_NEW_PUSH_EVENT %d Posted",pushPayload.push_id));

            rtn = CORE_PostApplicationEvent(EV_NEW_PUSH_CRID, &pushPayload,
                                                sizeof(PL_NEW_PUSH_CRID));
#ifdef ENABLE_UNIFIED_PLANNER_XPUSH 
            if (PPM_API_STATUS_OK !=
                PPM_API_PostExtEvent(EV_NEW_PUSH_CRID, &pushPayload, sizeof(PL_NEW_PUSH_CRID)))
            {
                PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionStorePushCRID",
                          "PPM_API_PostExtEvent Failed"));
            }
#endif

            /* If informing the EPG failed, then release information held. */
            if (rtn != OK)
            {
                PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridActionStorePushCRID",
                          "EV_NEW_PUSH_EVENT Post Failed.Remove it from List"));
                /*
                 * Remove the Push Crid from the List maintained so that
                 * its posted again in the next Search Cycle
                 */
                RemovePushCridFromStore(pushPayload.push_id);
            }

            /* Access the next link item */
            nwPushCrid = p_listItem->nextPushCrid;

            /*
             * Release the Memory of the Push Group after the details in it
             * are posted to Application
             */
            CMIMemoryUnlock(oldPushTag);
            (void)CMIMemoryRelease(&oldPushTag);
        }
    }
#endif
    return OK;
}
#endif /*XPUSH_USED*/
/*****************************************************************************
 *
 *  Function Name   : CridActionPostMatches
 *  Description     : Post previous stored matched handles onto the PSC.
 *
 *  Parameters      : payload - not used
 *  Changes         : N/A
 *  Returns         : OK
 *
 ****************************************************************************/
STATUS CridActionPostMatches(void *payload)
{
    /*NOTUSED*/
    payload = payload;

    /* Post outstanding handles to XTV services */
    PostOutStandingHandles();

    return OK;
}

/*****************************************************************************
 *
 *  Function Name   : CridActionReleaseEvnt
 *  Description     : Release a specifc event associated with a search ID
 *
 *  Parameters      : payload - contains search handle and event information
 *  Changes         : N/A
 *  Returns         : OK
 *
 ****************************************************************************/
 STATUS CridActionReleaseEvnt(void * payload)
{
    CR_SEARCH_ID searchId = 0;

    /* Find the search ID associated  with the crid handle */
    searchId = CridSRSgetSearchID( &((CRI_PL_RELEASE_EVNT *)payload)->cridHandle );

    /*
     * The XT-310 API interafce will normally prevent an invalid handle getting
     * to the interface task. However an additional check is included if there
     * are race conditions.
     */
    if (searchId != INVALID_SEARCH_TAG)
    {
        /*
         * Payload already contains the event to be deleted.
         */
        (void)CrRemoveNonMatchingEvent(searchId, &((CRI_PL_RELEASE_EVNT *)payload)->eventData);
    }

    return OK;
}
/*****************************************************************************
 *
 *  Function Name   : CridActionDeleteEvnt
 *  Description     : Delete a specifc event associated with a search ID from the store
 *                  : So that CRID will try to find and report the event again to XTV for rebooking
 *
 *  Parameters      : payload - contains search handle and event information
 *  Changes         : N/A
 *  Returns         : OK
 *
 ****************************************************************************/
 STATUS CridActionDeleteEvnt(void * payload)
{
    CR_SEARCH_ID searchId = 0;

    /* Find the search ID associated  with the crid handle */
    searchId = CridSRSgetSearchID( &((CRI_PL_RELEASE_EVNT *)payload)->cridHandle );

    /*
     * The XT-310 API interafce will normally prevent an invalid handle getting
     * to the interface task. However an additional check is included if there
     * are race conditions.
     */
    if (searchId != INVALID_SEARCH_TAG)
    {
        (void)CrRemoveMatchingEvent(searchId, &((CRI_PL_RELEASE_EVNT *)payload)->eventData);
    }

    return OK;
}

/*****************************************************************************
 *    Private Functions
 ****************************************************************************/
/*****************************************************************************
 *
 *  Function Name     : StoreHandle
 *  Description       : Stores the generated matched handle, whilst XTV
 *                      services are to busy to handle new handles. If the
 *                      handle cannot be stored then release it.
 *
 *  Parameters        : item_handle - new matched handle
 *  Changes           : The client data
 *  Returns           : N/A
 *
 ****************************************************************************/
static void StoreHandle( const XULONG item_handle )
{
    /* Store pending handles that need to be sent to the XTV sevices */
    if (outStandingHandles[pendingHandleCnt] == EMPTY_HANDLE)
    {
        outStandingHandles[pendingHandleCnt] = item_handle;
        ++pendingHandleCnt;

        /* Array outStandingHandles[] is treated as a circular array */
        if (pendingHandleCnt >= MAX_PENDING_HANDLES)
        {
            pendingHandleCnt = 0;
        }
    }
    else
    {
        /* Cannot store any more handles, so release the information */
         CridSRSreleaseResult( item_handle );
    }

    /* remember the fact that handles are stored */
    handlesStored = TRUE;
}

/*****************************************************************************
 *
 *  Function Name     : PostOutStandingHandles
 *  Description       : Post any outstanding handles to XTV services
 *
 *  Parameters        : None
 *  Changes           : N/A
 *  Returns           : N/A
 *
 ****************************************************************************/
static void PostOutStandingHandles( void )
{
    XUSHORT  handleIndex = 0;
    XSTATUS xRetVal = XSTATUS_OK;

    delayPostingTmrID = INVALID_TIMER_ID;

    while(handleIndex < MAX_PENDING_HANDLES)
    {
        if(EMPTY_HANDLE != outStandingHandles[handleIndex])
        {
            xRetVal = CRIDRES_CB_ResultAvailable( clientDataHandle,
                                                outStandingHandles[handleIndex] );

            if (xRetVal == XSTATUS_ERROR)
            {
                /* release handle since it will never be requested. */
              CridSRSreleaseResult( outStandingHandles[handleIndex] );

              CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PostOutStandingHandles", "Error Handle released:%d", outStandingHandles[handleIndex]));
            }
            else if (xRetVal == XSTATUS_OK)
            {

                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PostOutStandingHandles", "Handle Posted:%d", outStandingHandles[handleIndex]));
                outStandingHandles[handleIndex] = EMPTY_HANDLE;
                handlesStored = FALSE;
            }
            else
            {
                handlesStored = TRUE;
                      CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PostOutStandingHandles", "Handle Not Posted:%d", outStandingHandles[handleIndex]));
                   break;
            }
        }

       handleIndex++;

    }
   if (handlesStored == TRUE)
   {
       (void)TimerSetTimerEx(&delayPostingTmrID, TWO_SECONDS, CRI_EV_QUEUE,
                                CRI_TASK, CRI_TASK, CRI_EV_POST_MATCHES);
   }
}

