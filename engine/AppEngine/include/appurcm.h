/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified conflict manager                            *
*  Task/Module Name    :  AppEngine RCM module                                *
*  File Name           :  rcm.h                                               *
*  Author              :  Chinnu R                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
******************************************************************************/
#ifndef _APP_URCM_H_
#define _APP_URCM_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*************************************Enums************************************/
/* Possible Action requests from EPG */
typedef enum _APPURCM_ACTION_TYPE
{
    APPURCM_ACTION_TYPE_START = 0,

    APPURCM_ACTION_CHECK_CONFLICT = 1,
    APPURCM_ACTION_GET_CONFLICT_ITEMLIST = 2,
    APPURCM_ACTION_GET_RESOLUTION_SET = 3,
    APPURCM_ACTION_RESOLVE_CONFLICT = 4,

    APPURCM_ACTION_TYPE_END
}APPURCM_ACTION_TYPE;

#define NO_OF_MANDATORY_CONFLICT_INITIATOR_PARAMS 3
/*
 * Conflict Initiator param types -directly mapped to application interface
 * ConflictParamType
 */
typedef enum _CONFLICT_INITIATOR_PARAM_TYPE
{
    CONFLICT_INITIATOR_PARAM_TYPE_START = 0,

    CONFLICT_INITIATOR_PARAM_TYPE_LOCATOR = 1,
    CONFLICT_INITIATOR_PARAM_TYPE_TARGET_TYPE = 2,
    CONFLICT_INITIATOR_PARAM_TYPE_TARGET_NAME = 3,
    CONFLICT_INITIATOR_PARAM_TYPE_CONFLICT_ITEM_TYPE = 4,
    CONFLICT_INITIATOR_PARAM_TYPE_DISK_PARTITION_TYPE = 5,
    CONFLICT_INITIATOR_PARAM_TYPE_TBR_START_TIME = 6,
    CONFLICT_INITIATOR_PARAM_TYPE_TBR_DURATION = 7,

    CONFLICT_INITIATOR_PARAM_TYPE_END
}CONFLICT_INITIATOR_PARAM_TYPE;

/* Engine RCM status -directly mapped ConflictException exposed to application */
typedef enum _ENG_URCM_STATUS
{
    ENG_URCM_STATUS_OK                           = 0,
    ENG_URCM_STATUS_ERROR                        = 1,
    ENG_URCM_STATUS_INVALID_PARAM                = 2,
    ENG_URCM_STATUS_MODULE_NOT_INITIALIZED       = 3,
    ENG_URCM_STATUS_RESOLVER_FULL                = 4,
    ENG_URCM_STATUS_REQUEST_FULL                 = 5,
    ENG_URCM_STATUS_OUT_OF_MEMORY              = 6
} ENG_URCM_STATUS;

/*************************************Structures*******************************/
/* Payload associated with response for request on conflicts */
typedef struct _APPURCM_ACTION_RESPONSE_PL
{
    APPURCM_ACTION_TYPE action_type;
    ENG_URCM_STATUS response_status;
    /*
     * extra_data carries 'no_of_repsonse items' in case of 'check conflict',
     * 'getConflictitems', 'GetconflictSets'.
     */
    ULONG no_of_response_items;
    union
    {
        URCM_CONFLICTED_ITEM *conflict_items;
        URCM_CONFLICTED_SET  *conflict_sets;
        URCM_TARGET_CONFLICT_STATUS *status_on_targets;
    }urcm_response;
}APPURCM_ACTION_RESPONSE_PL;

/* Payload associated with response for resolve conflict request
 * which is seperated from 'APPURCM_ACTION_RESPONSE_PL' beacuse of internal
 * caching of payload is not required
 */
typedef struct _APPURCM_RESOLVE_RESPONSE_PL
{
    URCM_USER_TAG user_tag;
    ENG_URCM_STATUS response_status;
    URCM_CONFLICT_STATUS conflict_status;
}APPURCM_RESOLVE_RESPONSE_PL;

/* Payload of system generated conflict events from URCM
 */
typedef struct _APPURCM_CONFLICT_EVENT_PL
{
    URCM_CONFLICT_INITIATOR conflict_initiator;
    URCM_CONFLICT_NOTIFICATION notification;
    ULONG conflict_mask;
}APPURCM_CONFLICT_EVENT_PL;

/* Function pointer to nofify system generated conflicts */
typedef void (*APPURCMConflictCb)(_in_ ULONG conflict_notification,
    _in_ ULONG conflict_mask, _in_ ULONG loc_type);

/* Function pointer to nofify the response for the queries on a conflict */
typedef void (*APPURCMActionResponseCb)(_in_ ULONG user_tag,
    _in_ APPURCM_ACTION_TYPE action_type, _in_ ENG_URCM_STATUS response_status,
    _in_ ULONG extra_data);

typedef void (*APPURCMGetConflictItemsCb)(_in_ URCM_CONFLICTED_ITEM *conflict_items,
    _in_ USHORT no_of_items);

/***************External API declarations**************************************/
/*****************************************************************************
*
* Function Name :   APPURCM_Init
* Description   :   initializes.URCM module and registers callback to get the
*                   immediate conflicts from URCM.
* Parameters    :   None.
*
* Returns       :   STATUS.
*
*****************************************************************************/
STATUS APPURCM_Init(void);

/*****************************************************************************
*
* Function Name :   APPURCM_EventHandler
* Description   :   Handles the events related with conflict.
*
*
* Parameters    :   event - @Refer AP_EV_XCONFLICT_NOTIFY in appevent.h.
*                   *payload -
*
* Returns       :   STATUS.
*
*****************************************************************************/
STATUS APPURCM_EventHandler(_in_ ULONG event, _in_ void *payload);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMRegisterImmediateConflictListerner
* Description   :   Allows application to register the listener with AppEngine to
*                   get the immediate(system generated) conflicts.
* Parameters    :   callback - application function to be called when conflict
*                              raises.
*
* Returns       :   None.
*
*****************************************************************************/
void ENGAPIURCMRegisterImmediateConflictListerner(
    _in_ APPURCMConflictCb callback);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMRegisterActionResponseListerner
* Description   :   Allows application to register the listener with AppEngine to
*                   get the response for the queries on a conflict.
* Parameters    :   callback - application function to be called.
*
* Returns       :   None.
*
*****************************************************************************/
void ENGAPIURCMRegisterActionResponseListerner(
    _in_ APPURCMActionResponseCb callback);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMCheckConflict
* Description   :   Conflict check enquiry with URCM.
* Parameters    :   *initiator - on which event the conflict check required
*                   *user_tag  - which returns unique request tag
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMCheckConflict(
    _in_ URCM_CONFLICT_INITIATOR *initiator, _out_ ULONG *user_tag);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMRetrieveConflictCheckStatus
* Description   :   Retrieving the conflict check response data from AppEngine's cache
* Parameters    :   **urcm_conf_status - which returns the cache pointer of
                                        conflict status
*                   user_tag  - to identify for which request tag data required
*                   *no_Of_items - no of items filled in urcm_conf_status
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMRetrieveConflictCheckStatus(
    _out_ URCM_TARGET_CONFLICT_STATUS **urcm_conf_status, _in_ ULONG user_tag,
    _out_ USHORT *no_Of_items);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMResolveConflict
* Description   :   Conflict resolve request with URCM.
* Parameters    :   *initiator - to which event the conflict resolve required
*                   *sel_conflict_set  - user seleted set to resolve
*                   conflict_type - conflict type to resolve
*                   *user_tag - which returns unique request tag
*                   is_commit - to identify whether to commit resolve items or not
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMResolveConflict(
    _in_ URCM_CONFLICT_INITIATOR *initiator, _in_ URCM_CONFLICTED_SET *sel_conflict_set,
    _in_ ULONG conflict_type, _out_ ULONG *user_tag, _in_ BOOLEAN is_commit);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMGetConflictItemsList
* Description   :   Request to get Conflicted items with given initiator
* Parameters    :   *initiator - on which event the conflicting items required
*                   conflict_mask
*                   *user_tag - which returns unique request tag
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMGetConflictItemsList(
    _in_ URCM_CONFLICT_INITIATOR *initiator, _in_ ULONG conflict_mask,
    _out_ ULONG *user_tag);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMGetConflictListFromCache
* Description   :    Retrieving the conflict items from AppEngine's cache
* Parameters    :   **conflict_items - cached data pointer
*                   user_tag - to identify for which request tag data required
*                   set_index
*                   *no_of_items -  no of items filled in 'conflict_items'
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMGetConflictListFromCache(
    _out_ URCM_CONFLICTED_ITEM **conflict_items, _in_ ULONG user_tag,
    _in_ USHORT set_index, _out_ USHORT *no_of_items);


/*****************************************************************************
*
* Function Name :   ENGAPIURCMGetConflictSets
* Description   :   Request to get Conflict suggestion sets with given initiator
* Parameters    :   *initiator - on which event the suggestion sets required
*                   conflict_mask
*                   *user_tag - which returns unique request tag
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMGetConflictSets(
    _in_ URCM_CONFLICT_INITIATOR *initiator, _in_ ULONG conflict_mask,
    _in_ ULONG *user_tag);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMGetConflictListFromCache
* Description   :    Retrieving the conflict suggestion sets from AppEngine's cache
* Parameters    :   **conflict_sets - cached data pointer
*                   user_tag - to identify for which request tag data required
*                   set_index
*                   *no_of_sets -  no of items filled in 'conflict_sets'
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMRetrieveConflictSets(
    _out_ URCM_CONFLICTED_SET **conflict_sets, _in_ ULONG user_tag,
    _out_ USHORT *no_of_sets);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMFreeConflictResponseCache
* Description   :   Freeing up the appengine's cached response data one it is copied
*                   to Java objects (or) no more interested by application
*
* Parameters    :   user_tag
*
* Returns       :   void.
*
*****************************************************************************/
void ENGAPIURCMFreeConflictResponseCache(_in_ ULONG user_tag);


/*****************************************************************************
*
* Function Name :   ENGAPIURCMGetConflictEventInitiator
* Description   :   Retrieving the initiator info of run time conflict
*
* Parameters    :   *conflict_initiator -to be filled with ApEngine's cache data
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMGetConflictEventInitiator(
    _out_ URCM_CONFLICT_INITIATOR *conflict_initiator);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMGetConflictInitiatorParamTypes
* Description   :   Retrieving the initiator param types which triggers run time
*                   conflict, based on this type Java objects will be created in
*                   EPGEngine before noifying conflict event to application
*
* Parameters    :   *param_array
*                   *param_array_size
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMGetConflictInitiatorParamTypes(
    _in_ USHORT *param_array, _in_out_ USHORT *param_array_size);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMGetITVExitConflictEvent
* Description   :   To retrive the run time conflit info in case of iTV exit scenario
*
* Parameters    :   *notification_type - to be filled with conflict notification type
*                   *conflict_type_mask - to be filled with conflict type
*                   *loc_type - to be filled locator type of conflict initiator
*
* Returns       :   ENG_URCM_STATUS.
*
*****************************************************************************/
ENG_URCM_STATUS ENGAPIURCMGetITVExitConflictEvent(
    _out_ ULONG *notification_type, _out_ ULONG *conflict_type_mask,
    _out_ LOCATOR_TYPE *loc_type);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMCheckAndNotifyTunerImmediateConflict
* Description   :   To check Tuner Immediate conflict before Live tune request and
*                   notifies to application if conflict expected
*
* Parameters    :   *locator - the service locator going to be tuned
*                   *conflict_exists - returns conflict exists
*
* Returns       :   STATUS.
*
*****************************************************************************/
STATUS ENGAPIURCMCheckAndNotifyTunerImmediateConflict(
    _in_ LOCATOR * locator, _out_ BOOLEAN *conflict_exists);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMFreeRunTimeEventCache
* Description   :   Freeingup Cached run time conflict event info once data copied
*                   to Java objects
*
* Parameters    :   void
*
* Returns       :   void.
*
*****************************************************************************/
void ENGAPIURCMFreeRunTimeEventCache(void);

/*****************************************************************************
*
* Function Name :   ENGAPIURCMGetConflictItems
* Description   :   Get live tuner conflict items asynchronously through registered handler
* Parameters    :   *initiator - on which event the conflicting items required
*                   conflict_mask - URCM_CONFLICT_MASK
*                   callback - Will be called asynchronously with the conflicting items
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIURCMGetConflictItems(
    _in_ URCM_CONFLICT_INITIATOR *initiator, _in_ URCM_CONFLICT_MASK conflict_mask,
                            _in_ APPURCMGetConflictItemsCb callback);

#endif
