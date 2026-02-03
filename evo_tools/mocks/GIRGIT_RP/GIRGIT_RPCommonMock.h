/*
 * Copyright (c) Synamedia Limited 2026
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
 * GIRGIT_RPCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2026
 *
 * @brief This file contains the Mock Class declaration for GTest L2 Test cases
   for GIRGIT_RP (Resource Pool) module. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef GIRGIT_RP_COMMON_MOCK_H
#define GIRGIT_RP_COMMON_MOCK_H

#include <gmock/gmock.h>
#include "../EvoMockBase.h"

extern "C" {
#include "type.h"
#include "apitype.h"


#include "resourcepool.h"
}

class GIRGIT_RPCommonMock : public EvoMockBase
{
public:
    GIRGIT_RPCommonMock() {}
    ~GIRGIT_RPCommonMock() override {}

    /* Mock Method Declarations */
    MOCK_METHOD(STATUS, RPAPIRegisterResourcePoolUpdateListener, 
                (RESOURCE_POOL_HANDLE resourcepool_handle, RPChangeListener listener, RESOURCE_SCHEMA_FILTER schema_mask), ());
};

#endif // GIRGIT_RP_COMMON_MOCK_H
