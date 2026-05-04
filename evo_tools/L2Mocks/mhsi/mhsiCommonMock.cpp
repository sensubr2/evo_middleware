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
 * mhsiCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for mhsi interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#include "mhsiCommonMock.h"

extern "C"
{

/* Mock Function Implementation - Diagnostics Info Retrieval */
MHSI_API_STATUS MHSI_API_GetDiagnosticsInfo(UBYTE *diaginfo_buffer, USHORT buffer_size)
{
    return (GetInstance<mhsiCommonMock>().MHSI_API_GetDiagnosticsInfo(diaginfo_buffer, buffer_size));
}

} /* extern "C" */
