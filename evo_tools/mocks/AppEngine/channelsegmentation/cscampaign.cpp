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
 * cscampaign.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-07-2025
 *
 * @brief This file contains Mock Function Implementations for GTest L1 test
 *        cases for cscampaign.c. It uses the Unique AppEngine_cscampaignMock
 *        class object to handle C to CPP call transition for functions specific
 *        to the cscampaign module.
 */

#include "cscampaignMock.h"

/* Mock Function Implementations */
STATUS CSUTIL_GetCampaignFileData(UBYTE **binary_data, ULONG *ffs_data_size)
{
    return (GetInstance<AppEngine_cscampaignMock>().CSUTIL_GetCampaignFileData(binary_data, ffs_data_size));
}

void APPBASE_GetLongFromByteArray(UBYTE *array, ULONG *value)
{
    GetInstance<AppEngine_cscampaignMock>().APPBASE_GetLongFromByteArray(array, value);
}

void CSACQUISITION_AcquisitionStart(void)
{
    GetInstance<AppEngine_cscampaignMock>().CSACQUISITION_AcquisitionStart();
}

BOOLEAN CSUTIL_HasBytes(ULONG ffs_data_size, ULONG offset, ULONG num_bytes)
{
    return (GetInstance<AppEngine_cscampaignMock>().CSUTIL_HasBytes(ffs_data_size, offset, num_bytes));
}
STATUS CSUTIL_GetCampaignFileDataFromRAM(UBYTE **binary_data, ULONG *ffs_data_size)
{
    return (GetInstance<AppEngine_cscampaignMock>().CSUTIL_GetCampaignFileDataFromRAM(binary_data, ffs_data_size));
}