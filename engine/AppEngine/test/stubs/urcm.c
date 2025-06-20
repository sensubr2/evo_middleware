
/*! @file urcm.c
 *  @brief
 *
 *  It provides all the conflict related exposed data structures and interfaces from URCM.
 */

/*! Include file*/

#include "urcm.h"

static URCM_IMM_CONFLICT_NOTIFY_LISTENER conflict_event_listener = NULL;
static ULONG event_notify_mask = 0;
/*! Definitions*/

/******************************************************************************
 *	Function Name : URCM_Init
 *****************************************************************************/

URCM_STATUS URCM_Init (void)
{
    return URCM_STATUS_OK;
}

/******************************************************************************
 *	Function Name : URCM_Term
 *****************************************************************************/
URCM_STATUS URCM_Term (void)
{
    return URCM_STATUS_OK;
}

/******************************************************************************
 *  Function Name : URCM_RegisterImmConflictListener
 *****************************************************************************/
URCM_STATUS URCM_RegisterImmConflictListener(
                        URCM_RESOLVER_ID  						   *resolver_id,
                        ULONG										notify_mask,
                        URCM_IMM_CONFLICT_NOTIFY_LISTENER           notification_listener )
{
    event_notify_mask = notify_mask;
    conflict_event_listener = notification_listener;
    return URCM_STATUS_OK;
}

/******************************************************************************
 *  Function Name : URCM_CheckConflict
 *****************************************************************************/
URCM_STATUS URCM_CheckConflict(URCM_CONFLICT_INITIATOR *initiator,
    URCM_CHECK_CONFLICT_CALLBACK callback, URCM_USER_TAG user_tag)
{
    URCM_RESPONSE response = {0};
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_TARGET target = {0};
    USHORT no_of_targets = 0;

    if ((NULL != initiator) && (NULL != initiator->content_identifier))
    {
        if ((NULL != initiator->target) &&
            (URCM_TARGET_TYPE_ANY != initiator->target->target_type))
        {
            targets.target = initiator->target;
            no_of_targets = 1;
        }

        if (URCM_REQUEST_TYPE_RECORD == initiator->request_type)
        {
            targets.conflict_mask = URCM_CONFLICT_MASK_TUNER_PREDICTED;
        }

        targets.target_status = URCM_STATUS_OK;
        response.req_status = URCM_STATUS_OK;
        response.user_tag = user_tag;
    }
    else
    {
        response.req_status = URCM_STATUS_ERROR;
    }

    callback(&response, &targets, no_of_targets);

    return URCM_STATUS_OK;
}

/******************************************************************************
 *  Function Name : URCM_CheckConflictSynch
 *****************************************************************************/
URCM_STATUS URCM_CheckConflictSynch(
													URCM_CONFLICT_INITIATOR      *initiator,
													URCM_TARGET_CONFLICT_STATUS  *targets,
													USHORT						 *no_of_targets	   )
{
    return URCM_STATUS_OK;
}

/******************************************************************************
 *  Function Name : URCM_GetConflictSets
 *****************************************************************************/
URCM_STATUS URCM_GetConflictSets(
												URCM_CONFLICT_INITIATOR      *initiator,
												ULONG		      			  conflict_mask,
												URCM_CONFLICT_SETS_CALLBACK   callback,
												URCM_USER_TAG                 user_tag       )
{
    URCM_RESPONSE response = {0};
    URCM_CONFLICTED_SET conflict_sets[3] = {0};
    URCM_CONFLICTED_ITEM conflict_items[2] = {0};

    USHORT no_of_sets = 0;

    if ((NULL != initiator) && (NULL != initiator->content_identifier))
    {
        if ((NULL != initiator->target) &&
            (URCM_TARGET_TYPE_ANY != initiator->target->target_type))
        {
            conflict_items[0].conflicting_type = URCM_CONFLICT_ITEM_TYPE_INITIATING;
            conflict_items[0].content_identifier = initiator->content_identifier;
            conflict_items[0].content_identifier_len = initiator->content_identifier_len;
            conflict_items[0].item_type = initiator->request_type;

            conflict_sets[0].conflict_items = conflict_items;
            conflict_sets[0].no_of_items = 1;
            conflict_sets[0].target = initiator->target;
            conflict_sets[0].type = URCM_CONFLICT_SET_TYPE_INITIATING;

            conflict_items[0].conflicting_type = URCM_CONFLICT_ITEM_TYPE_INITIATING;
            conflict_items[0].content_identifier = "dvb:\\100.102.104.106";
            APIStrLen("dvb:\\100.102.104.106", &conflict_items[0].content_identifier_len);
            conflict_items[0].item_type = initiator->request_type;

            conflict_sets[0].conflict_items = conflict_items;
            conflict_sets[0].no_of_items = 2;
            conflict_sets[0].target = initiator->target;
            conflict_sets[0].type = URCM_CONFLICT_SET_TYPE_SUFFICIENT;

            no_of_sets = 3;
}
        else
        {
            conflict_items[0].conflicting_type = URCM_CONFLICT_ITEM_TYPE_INITIATING;
            conflict_items[0].content_identifier = initiator->content_identifier;
            conflict_items[0].content_identifier_len = initiator->content_identifier_len;
            conflict_items[0].item_type = initiator->request_type;

            conflict_sets[0].conflict_items = conflict_items;
            conflict_sets[0].no_of_items = 1;
            conflict_sets[0].target = initiator->target;
            conflict_sets[0].type = URCM_CONFLICT_SET_TYPE_INITIATING;

            no_of_sets = 2;
        }

        response.req_status = URCM_STATUS_OK;
        response.user_tag = user_tag;
    }
    else
    {
        response.req_status = URCM_STATUS_ERROR;
    }

    callback(&response, &conflict_sets, no_of_sets);

    return URCM_STATUS_OK;
}

/******************************************************************************
 *  Function Name : URCM_GetConflictItems
 *****************************************************************************/
URCM_STATUS URCM_GetConflictItems(
												URCM_CONFLICT_INITIATOR      *initiator,
												ULONG		      			  conflict_mask,
												URCM_CONFLICT_ITEMS_CALLBACK  callback,
												URCM_USER_TAG                 user_tag       )
{
    URCM_RESPONSE response = {0};
    URCM_CONFLICTED_ITEM conflict_items[3] = {0};

    USHORT no_of_items = 0;

    if ((NULL != initiator) && (NULL != initiator->content_identifier))
    {
        if ((NULL != initiator->target) &&
            (URCM_TARGET_TYPE_ANY != initiator->target->target_type))
        {
            conflict_items[0].conflicting_type = URCM_CONFLICT_ITEM_TYPE_INITIATING;
            conflict_items[0].content_identifier = initiator->content_identifier;
            conflict_items[0].content_identifier_len = initiator->content_identifier_len;
            conflict_items[0].item_type = initiator->request_type;

            conflict_items[1].conflicting_type = URCM_CONFLICT_ITEM_TYPE_INITIATING;
            conflict_items[1].content_identifier = "dvb:\\100.102.104.106";
            APIStrLen("dvb:\\100.102.104.106", &conflict_items[1].content_identifier_len);
            conflict_items[1].item_type = initiator->request_type;

            no_of_items = 3;
}
        else
        {
            conflict_items[0].conflicting_type = URCM_CONFLICT_ITEM_TYPE_INITIATING;
            conflict_items[0].content_identifier = initiator->content_identifier;
            conflict_items[0].content_identifier_len = initiator->content_identifier_len;
            conflict_items[0].item_type = initiator->request_type;

            no_of_items = 2;
        }

        response.req_status = URCM_STATUS_OK;
        response.user_tag = user_tag;
    }
    else
    {
        response.req_status = URCM_STATUS_ERROR;
    }

    callback(&response, &conflict_items, no_of_items);

    return URCM_STATUS_OK;
}

/******************************************************************************
 *  Function Name : URCM_ResolveConflict
 *****************************************************************************/
URCM_STATUS URCM_ResolveConflict(
											URCM_CONFLICT_INITIATOR       *initiator,
											ULONG						   conflict_mask,
											URCM_CONFLICTED_SET	  	      *sel_conflict_set,
											BOOLEAN						   is_commit,
											URCM_RESOLVE_CONFLICT_CALLBACK callback,
											URCM_USER_TAG				   user_tag			  )
{
    URCM_RESPONSE response = {0};
    URCM_CONFLICT_STATUS conflict_status = URCM_CONFLICT_STATUS_RESOLVED;

    if ((NULL != initiator) && (NULL != initiator->content_identifier))
    {
        if ((NULL != initiator->target) &&
            (URCM_TARGET_TYPE_ANY != initiator->target->target_type))
        {
            conflict_status = URCM_CONFLICT_STATUS_ALREADY_RESOLVED;

        }

        response.req_status = URCM_STATUS_OK;
        response.user_tag = user_tag;
    }
    else
    {
        response.req_status = URCM_STATUS_ERROR;
    }

    callback(&response, conflict_status);

    return URCM_STATUS_OK;
}



