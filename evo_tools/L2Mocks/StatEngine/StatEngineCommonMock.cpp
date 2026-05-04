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
 * StatEngineCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for StatEngine interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#include "StatEngineCommonMock.h"

extern "C"
{

/* Mock Function Implementation - SEDBM Services */
SESTATUS SEDBM_GetSENVRAMRecoveryData(SEUSHORT *recover_items, SEUBYTE *recover_count)
{
    return GetInstance<StatEngineCommonMock>().SEDBM_GetSENVRAMRecoveryData(recover_items, recover_count);
}

/* Mock Function Implementation - SEINIT Services */
SESTATUS SEINIT_AddClient(SE_CLIENT_PARAMS *client_params, SE_CLIENT_HANDLE *handle)
{
    return GetInstance<StatEngineCommonMock>().SEINIT_AddClient(client_params, handle);
}

} /* extern "C" */
