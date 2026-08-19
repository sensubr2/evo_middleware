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
 * MHC_STATISTICS_ENGINECommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 21-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for sequery.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "MHC_STATISTICS_ENGINECommonMock.h"

extern "C" {

/* Mock Function Implementation - Query Operations */
SESTATUS SEQUERYAPI_GetList(SE_LIST_PARAM *list_param, SEUSHORT start_index, SEUSHORT *num_items, void *memory)
{
    return (GetInstance<MHC_STATISTICS_ENGINECommonMock>().SEQUERYAPI_GetList(list_param, start_index, num_items, memory));
}

/* Mock Function Implementation - Config Operations */
SESTATUS SECONFIGAPI_GetConfigParam(SE_CFG_TYPE cfg_type, void *param)
{
    return (GetInstance<MHC_STATISTICS_ENGINECommonMock>().SECONFIGAPI_GetConfigParam(cfg_type, param));
}

}
