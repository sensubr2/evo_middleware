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
 * urcmCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for urcm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef URCM_MOCK_HEADER
#define URCM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "urcm.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class urcmCommonMock
 * @brief Mock class for all public APIs in urcm.h
 */
class urcmCommonMock : public EvoModuleMock
{
public:
    virtual ~urcmCommonMock(){}

    // Mock APIs for urcm.h public functions
    MOCK_METHOD(URCM_STATUS, URCM_Init, (), ());
    MOCK_METHOD(URCM_STATUS, URCM_Term, (), ());
    MOCK_METHOD(URCM_STATUS, URCM_RegisterImmConflictListener, (URCM_RESOLVER_ID *resolver_id, ULONG notify_mask, URCM_IMM_CONFLICT_NOTIFY_LISTENER notification_listener), ());
    MOCK_METHOD(URCM_STATUS, URCM_CheckConflict, (URCM_CONFLICT_INITIATOR *initiator, URCM_CHECK_CONFLICT_CALLBACK callback, URCM_USER_TAG user_tag), ());
    MOCK_METHOD(URCM_STATUS, URCM_CheckConflictSynch, (URCM_CONFLICT_INITIATOR *initiator, URCM_TARGET_CONFLICT_STATUS *targets, USHORT *no_of_targets), ());
    MOCK_METHOD(URCM_STATUS, URCM_GetConflictSets, (URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask, URCM_CONFLICT_SETS_CALLBACK callback, URCM_USER_TAG user_tag), ());
    MOCK_METHOD(URCM_STATUS, URCM_GetConflictItems, (URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask, URCM_CONFLICT_ITEMS_CALLBACK callback, URCM_USER_TAG user_tag), ());
    MOCK_METHOD(URCM_STATUS, URCM_ResolveConflict, (URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask, URCM_CONFLICTED_SET *sel_conflict_set, BOOLEAN is_commit, URCM_RESOLVE_CONFLICT_CALLBACK callback, URCM_USER_TAG user_tag), ());
    MOCK_METHOD(ULONG, URCM_GetXClientID, (), ());
};

#endif /* URCM_MOCK_HEADER */