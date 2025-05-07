/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  EIT EVENT
*  File Name           :  
*  Author              :  Ian Parsons
*  Originated          :  28/02/96 18:57:03
*
*  Description         :  Manage NVOD Event List
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   blands  $$Date:   Sep 08 2004 12:25:44  $
*
******************************************************************************/
#include "type.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "mangnvod.h"


/*******************************************************************************
 *
 *  Function Name : ManageNVODEventList
 *  Description   : Manages the storage and retrieval of the NVOD event directory. Reference
 *                : events are indexed in the unordered list by reference service id and
 *                : reference event id. 
 *                : The list (array) in this file holds a pointer to the head of the reference 
 *                : linked list. The actual nvod event pointed to, references the next nvod 
 *                : event for that service / ref event id in an ordered linked list managed 
 *                : by AddNvodRefEvent() and UnlinkNvodRefEvent() in eitdata.c
 *
 *  Parameters    : USHORT us_command
 *                : Command specifier. This can be:
 *                : NVODEV_MGR_ADD_REF_SVC      Adds a reference service id to the list
 *                : NVODEV_MGR_DELETE_REF_SVC   Removes a reference service id from the list
 *                :                             Do not use during an enumeration sequence.
 *                : NVODEV_MGR_FIND_REF_SVC     Returns a pointer to the first nvod event for 
 *                                              the specified service / ref event id
 *                : NVODEV_MGR_UPDATE_SLOT      Updates the event slot number for the specified
 *                :                             reference service
 *                : SERVICE_REF *p_ref_service  The ref svc ident for adding or finding a service.
 *                :                             A pointer to a constant service_ref is passed in order
 *                :                             to increase memory and speed efficiency. Can be NULL
 *                : EIT_NVOD_REF_EVENT 
 *                  *ref_event                  nvod ref event pointer to be found / added to the list
 *
 *  Changes       : event_directory (depending on command)
 *
 *  Returns       : STATUS includes :
 *                : OK
 *                : NVODEV_ERR_LIST_FULL        All locations in the ref service list are full
 *                : NVODEV_ERR_SVC_NOT_FOUND    The specified service was not found in the list
 *                : NVODEV_ERR_NO_COMMAND       Command was not recognised
 *                : NVODEV_ERR_SVC_DUPLICATE    Reference service already in list on add command
 *    
 ******************************************************************************/

STATUS ManageNVODEventList(USHORT us_command, const NVOD_REF_EVENT_INFO *p_ref_service,	
                                                                EIT_NVOD_REF_EVENT *ref_event)
{
    static NVOD_EVENT_LIST_ENTRY event_directory [NVOD_EVENT_LIST_SIZE];
    STATUS status = NVODEV_ERR_NO_COMMAND;
    int n_count;

    switch (us_command)
    {
        case NVODEV_MGR_ADD_REF_SVC:
            /* Check to see if reference service already exists in list*/
            status = OK;
            for (n_count = 0; n_count < NVOD_EVENT_LIST_SIZE; ++n_count)
            {
                /* Unallocated entries are signalled by a zero reference service id. Therefore, unallocated*/
                /* entries are skipped by the first test as the ref service id argument should be non zero.*/
                if ((event_directory [n_count].us_reference_service_id == p_ref_service->service_id) &&
                (event_directory [n_count].us_original_network_id == p_ref_service->original_network_id) &&
                (event_directory [n_count].us_reference_event_id == p_ref_service->event_id))
                {
                    status = NVODEV_ERR_SVC_DUPLICATE;
                    break;	/* breaks for, not case.*/
                }
            }

            if (status == OK)	/* if no duplicates*/
            {
                /* Find a free entry in the list*/
                for (n_count = 0; n_count < NVOD_EVENT_LIST_SIZE; ++n_count)
                {
                    if (event_directory [n_count].us_reference_service_id == 0)
                    break;
                }

                if (n_count < NVOD_EVENT_LIST_SIZE) /* was a free location found ?*/
                {
                    event_directory [n_count].us_reference_service_id = p_ref_service->service_id;
                    event_directory [n_count].us_original_network_id = p_ref_service->original_network_id;
                    event_directory [n_count].us_reference_event_id = p_ref_service->event_id;
                    event_directory [n_count].event_ref_head = *ref_event; /* copy even if invalid*/
                }
                else	/* no free entry found in register*/
                {
                    status = NVODEV_ERR_LIST_FULL;
                }
            }
            break;

        case NVODEV_MGR_DELETE_REF_SVC:
        case NVODEV_MGR_FIND_REF_SVC:
        case NVODEV_MGR_UPDATE_SLOT:

            status = NVODEV_ERR_SVC_NOT_FOUND;

            /* Search the directory for the required service (including correct reference event id)*/
            for (n_count = 0; n_count < NVOD_EVENT_LIST_SIZE; ++n_count)
            {
                /* Unallocated entries are signalled by a zero reference service id. Therefore, unallocated*/
                /* entries are skipped by the first test as the ref service id argument should be non zero.*/
                if ((event_directory [n_count].us_reference_service_id == p_ref_service->service_id) &&
                (event_directory [n_count].us_original_network_id == p_ref_service->original_network_id) &&
                (event_directory [n_count].us_reference_event_id == p_ref_service->event_id))
                {
                    status = OK;
                    break; /* case break. Quicker/less code than subsequent test*/
                }
            }

            if (status == OK)
            {
                if (us_command == NVODEV_MGR_FIND_REF_SVC)
                {
                    /* If the service was found, update the client with the slot pointer. It could be zero.*/
                    if (ref_event != NULL)	/* ensure a return address has been provided*/
                    {
                        *ref_event = event_directory [n_count].event_ref_head;
                    }
                    else
                    {
                        status = ERROR;	/* can't reply as no pointer provided*/
                    }
                }
                else if (us_command == NVODEV_MGR_DELETE_REF_SVC)
                {
                    /* Simply remove the entry's allocation by zeroing the reference service id*/
                    /* Don't care about the pointer (deleting doesn't leave orphans) */
                    event_directory [n_count].us_reference_service_id = 0;
                }
                else /* must be NVODEV_MGR_UPDATE_SLOT because of switch selection*/
                {
                    if (ref_event != NULL)
                    {
                        event_directory [n_count].event_ref_head = *ref_event;
                    }
                    else
                    {
                        event_directory [n_count].event_ref_head.data_tag = NULL;
                        event_directory [n_count].event_ref_head.event_offset = (EIT_DATA_INVALID);
                    }
                }
            }
            break;
        default: /* default: don't need one - the default error condition (no command) has been set already.*/
            break;
        }
    return status;
}

