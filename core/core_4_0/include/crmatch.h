/*****************************************************************************
*  Copyright (c) 2004  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DirecTV Core
*  Task/Module Name    :  CRID Resolver Database Search task
*  File Name           :  crmatch.h
*  Author              :  Marjorie Jones
*  Originated          :  12/03/04
*
*  Description         :  This include file is part of the CRID Resolver. It
*                         defines the interfaces to the Matching Events Store
*                         and the Push CRIDs Store.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   pramodm  $$Date:   Oct 25 2005 16:16:12  $
*
******************************************************************************/

#ifndef CR_MATCH_HEADER
#define CR_MATCH_HEADER

/**********************************************************************
 * Function: CrAddMatchingEvent
 *
 * Description: This function tries to add the supplied matching
 *              event to the Matching Events Store
 *
 * Arguments  : event_data_ptr        pointer to data for matching program
 *                                    event
 *              metadata_str          pointer to metadata string
 *              search_id	     	  search_id which event matches
 *
 * Modifies   : action                What action took place
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/

extern STATUS CrAddMatchingEvent
            (const CR_EVENT_DATA *          event_data_ptr,
             const CR_SEARCH_ID             search_id,
                   CR_STORE_UPDATE_TYPE *   action);

/**********************************************************************
 * Function: CrRemoveMatchingEvent
 *
 * Description: This function removes the supplied matching event
 *              from the Matching Events Store
 *
 * Arguments  : search_id	     	  search_id which event to be removed
 *                                    had matched
 *              event_data_ptr        event data for matching program
 *                                    event to be removed
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/

extern STATUS CrRemoveMatchingEvent(const CR_SEARCH_ID      search_id,
                                    const CR_EVENT_DATA *   event_data_ptr);

/**********************************************************************
 * Function: CrRemoveNonMatchingEvent
 *
 * Description: This function removes the future instance of supplied matching event
 *              from the Matching Events Store so that in next search these instance 
 *              will get reported again to XTV
 *
 * Arguments  : search_id	     	  search_id which event to be removed
 *                                    had matched
 *              event_data_ptr        event data for matching program
 *                                    event to be removed
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/

extern STATUS CrRemoveNonMatchingEvent (const CR_SEARCH_ID      search_id,
                                    const CR_EVENT_DATA *   event_data_ptr);
/**********************************************************************
 * Function: CrRemoveAllMatchingEvents
 *
 * Description: This function removes all matching events for the
 *              supplied search id from the Matching Events Store
 *
 * Arguments  : search_id	     	  search_id which event matches
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/

extern STATUS CrRemoveAllMatchingEvents(const CR_SEARCH_ID  search_id);

/**********************************************************************
 * Function: CrPurgeStores
 *
 * Description: This function purges the Matching Event and Push CRID
 *              stores of old or out of date events.
 *
 * Arguments  : None
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/

extern STATUS CrPurgeStores (void);

/**********************************************************************
 * Function	  : GetMaxMatchingEventsInStore
 * Description:   Function returns the maximum events in store.
 * Arguments  :
 * Modifies   :
 * Returns    :
 ***********************************************************************/
USHORT GetMaxMatchingEventsInStore(void);

void RemovePushCridFromStore (ULONG push_id);

#ifdef SKEVT_B_SCHEDULE
/*******************************************************************************
 *
 *  Function Name     : CriPostGroupIdtoAPP
 *  Description       : Posting the Group Id to Application
 *  Parameters        : void
 *  Returns           : void 
 ******************************************************************************/
void CriPostGroupIdtoAPP(void);

/*******************************************************************************
 *
 *  Function Name     : CriPostMatchingEventtoXTV
 *  Description       : Posting the Matching Events List to XTV
 *  Parameters        : void
 *  Returns           : void 
 ******************************************************************************/
void CriPostMatchingEventtoXTV(void);

#endif /* SKEVT_B_SCHEDULE */

#endif /* CR_MATCH_HEADER */

