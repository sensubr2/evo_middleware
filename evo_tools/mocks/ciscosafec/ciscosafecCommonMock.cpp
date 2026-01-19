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
 * ciscosafecCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class for GTest L2 Test cases
    for ciscosafec SafeC library APIs. It uses Unique class object to handle C to CPP call transition.
 */

#include "ciscosafecCommonMock.h"
#include <string.h>

extern "C"
{

int memset_s(void *dest, size_t dmax, int c, size_t n)
{
    return GetInstance<ciscosafecCommonMock>().memset_s(dest, dmax, c, n);
}

int memcpy_s(void *dest, size_t dmax, const void *src, size_t slen)
{
    return GetInstance<ciscosafecCommonMock>().memcpy_s(dest, dmax, src, slen);
}

} /* extern "C" */
