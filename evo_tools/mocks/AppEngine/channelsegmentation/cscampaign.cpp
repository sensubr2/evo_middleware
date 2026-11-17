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
 * cscampaign.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-07-2026
 *
 * @brief This file contains the Mock Functions Implementation for GTest for
    cscampaign.c file. It uses the Unique AppEngine_cscampaignMock class object
    to handle C to CPP call transition.
 */

#include "cscampaignMock.h"

/* Mock Function Implementation */
extern "C" STATUS CSCAMPAIGN_Test_GetFileData(const UBYTE *path, UBYTE **binary_data, ULONG *ffs_data_size)
{
    return GetInstance<AppEngine_cscampaignMock>().CSUTIL_GetFileData(path, binary_data, ffs_data_size);
}

void APPBASE_GetLongFromByteArray(UBYTE *data, ULONG *value)
{
    GetInstance<AppEngine_cscampaignMock>().APPBASE_GetLongFromByteArray(data, value);
}

STATUS CSUTIL_GetCampaignFileHeader(UBYTE *header, ULONG header_capacity, ULONG *file_data_size)
{
    return GetInstance<AppEngine_cscampaignMock>().CSUTIL_GetCampaignFileHeader(
        header, header_capacity, file_data_size);
}

STATUS STORAGE_API_GetGeneralSettings(NVRAM_GENERAL_SETTINGS *general_settings)
{
    return GetInstance<AppEngine_cscampaignMock>().STORAGE_API_GetGeneralSettings(general_settings);
}