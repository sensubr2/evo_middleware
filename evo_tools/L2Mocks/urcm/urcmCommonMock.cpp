/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * urcmCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for urcm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "urcmCommonMock.h"

extern "C" {

/* Mock Function Implementation */
URCM_STATUS URCM_Init(void)
{
    return (GetInstance<urcmCommonMock>().URCM_Init());
}

URCM_STATUS URCM_Term(void)
{
    return (GetInstance<urcmCommonMock>().URCM_Term());
}

URCM_STATUS URCM_RegisterImmConflictListener(URCM_RESOLVER_ID *resolver_id, ULONG notify_mask, URCM_IMM_CONFLICT_NOTIFY_LISTENER notification_listener)
{
    return (GetInstance<urcmCommonMock>().URCM_RegisterImmConflictListener(resolver_id, notify_mask, notification_listener));
}

URCM_STATUS URCM_CheckConflict(URCM_CONFLICT_INITIATOR *initiator, URCM_CHECK_CONFLICT_CALLBACK callback, URCM_USER_TAG user_tag)
{
    return (GetInstance<urcmCommonMock>().URCM_CheckConflict(initiator, callback, user_tag));
}

URCM_STATUS URCM_CheckConflictSynch(URCM_CONFLICT_INITIATOR *initiator, URCM_TARGET_CONFLICT_STATUS *targets, USHORT *no_of_targets)
{
    return (GetInstance<urcmCommonMock>().URCM_CheckConflictSynch(initiator, targets, no_of_targets));
}

URCM_STATUS URCM_GetConflictSets(URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask, URCM_CONFLICT_SETS_CALLBACK callback, URCM_USER_TAG user_tag)
{
    return (GetInstance<urcmCommonMock>().URCM_GetConflictSets(initiator, conflict_mask, callback, user_tag));
}
URCM_STATUS URCM_GetConflictItems(URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask, URCM_CONFLICT_ITEMS_CALLBACK callback, URCM_USER_TAG user_tag)
{
    return (GetInstance<urcmCommonMock>().URCM_GetConflictItems(initiator, conflict_mask, callback, user_tag));
}

URCM_STATUS URCM_ResolveConflict(URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask, URCM_CONFLICTED_SET *sel_conflict_set, BOOLEAN is_commit, URCM_RESOLVE_CONFLICT_CALLBACK callback, URCM_USER_TAG user_tag)
{
    return (GetInstance<urcmCommonMock>().URCM_ResolveConflict(initiator, conflict_mask, sel_conflict_set, is_commit, callback, user_tag));
}

ULONG URCM_GetXClientID(void)
{
    return (GetInstance<urcmCommonMock>().URCM_GetXClientID());
}

}