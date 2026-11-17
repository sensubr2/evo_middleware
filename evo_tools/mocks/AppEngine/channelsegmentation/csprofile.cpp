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
 * csprofile.cpp
 * ============================
 *
 * @Author - Basavantakumar
 * @Created date - 26-07-2024
 *
 * @brief This file contains the Mock Functions Implementation for GTest for csprofile.c file. 
          it uses Unique AppEngine_csprofileMock class object to handle C to CPP call transition.
 */

#include "csprofileMock.h"

extern "C" void CSPROFILE_HandleCardStatus_Impl(UBYTE card_status);

extern "C" void CSPROFILE_Test_CSACQUISITION_ProfileProcessingComplete(void)
{
    GetInstance<AppEngine_csprofileMock>().CSACQUISITION_ProfileProcessingComplete();
}

/* Mock Function Implementation */
void CSPROFILE_HandleCardStatus(UBYTE card_status)
{
    GetInstance<AppEngine_csprofileMock>().CSPROFILE_HandleCardStatus(card_status);
    CSPROFILE_HandleCardStatus_Impl(card_status);
}

extern "C" STATUS CSPROFILE_Test_GetFileData(const UBYTE *path, UBYTE **profile_binary_data, ULONG *ffs_data_size)
{
    return GetInstance<AppEngine_csprofileMock>().CSUTIL_GetFileData(path, profile_binary_data, ffs_data_size);
}
extern "C" STATUS CSPROFILE_Test_OFSOpen(const UBYTE *path, ULONG *handle, ULONG *size, UBYTE *mode)
{
    return GetInstance<AppEngine_csprofileMock>().APPBASE_OFSOpen(path, handle, size, mode);
}
extern "C" STATUS CSPROFILE_Test_OFSRead(ULONG handle, UBYTE *data, ULONG *size)
{
    return GetInstance<AppEngine_csprofileMock>().APPBASE_OFSRead(handle, data, size);
}
extern "C" STATUS CSPROFILE_Test_OFSClose(ULONG handle)
{
    return GetInstance<AppEngine_csprofileMock>().APPBASE_OFSClose(handle);
}
extern "C" STATUS CSPROFILE_Test_StartTimer(ULONG *id, ULONG delay, TIMER_CALLBACK callback, TAG data)
{
    return GetInstance<AppEngine_csprofileMock>().TIMERUTIL_StartTimer(id, delay, callback, data);
}
extern "C" STATUS CSPROFILE_Test_StopTimer(ULONG id)
{
    return GetInstance<AppEngine_csprofileMock>().TIMERUTIL_StopTimer(id);
}
STATUS APPBASE_Malloc(ULONG size, void **ptr)
{
    return (GetInstance<AppEngine_csprofileMock>().APPBASE_Malloc(size, ptr));
}
STATUS APPBASE_Free(void **ptr)
{
    return (GetInstance<AppEngine_csprofileMock>().APPBASE_Free(ptr));
}
STATUS STORAGE_API_GetChannelSegmentationInfo(STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{
    return (GetInstance<AppEngine_csprofileMock>().STORAGE_API_GetChannelSegmentationInfo(channel_seg_info));
}
STATUS ENGAPIVideoguardGetCardStatus(UBYTE *card_status)
{
    return (GetInstance<AppEngine_csprofileMock>().ENGAPIVideoguardGetCardStatus(card_status));
}
STATUS ENGAPIVideoguardGetBouquetID(USHORT *bouquet_id)
{
    return (GetInstance<AppEngine_csprofileMock>().ENGAPIVideoguardGetBouquetID(bouquet_id));
}
STATUS ENGAPIVideoguardGetZipCode(UBYTE *zip_code)
{
    return (GetInstance<AppEngine_csprofileMock>().ENGAPIVideoguardGetZipCode(zip_code));
}
STATUS STORAGE_API_PutChannelSegmentationInfo(STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{
    return (GetInstance<AppEngine_csprofileMock>().STORAGE_API_PutChannelSegmentationInfo(channel_seg_info));
}
void APPBASE_GetShortFromByteArray(UBYTE *array, USHORT *value)
{
    GetInstance<AppEngine_csprofileMock>().APPBASE_GetShortFromByteArray(array, value);
}
BOOLEAN CASERVICEMAPPING_IsCAServiceIdAutorized(USHORT ca_service_id)
{
    return (GetInstance<AppEngine_csprofileMock>().CASERVICEMAPPING_IsCAServiceIdAutorized(ca_service_id));
}
STATUS ENGAPIVideoguardGetOPPVTable(USHORT slot, UBYTE *output_data, ULONG *output_data_size)
{
    return (GetInstance<AppEngine_csprofileMock>().ENGAPIVideoguardGetOPPVTable(slot, output_data, output_data_size));
}
STATUS APPBASE_Itoa(ULONG value, UBYTE *str, UBYTE base)
{
    return (GetInstance<AppEngine_csprofileMock>().APPBASE_Itoa(value, str, base));
}
STATUS VIDEOGUARD_GetLowBalanceType(LOWBALNCE_THRESHOLD_TYPE *threshold_type)
{
    return (GetInstance<AppEngine_csprofileMock>().VIDEOGUARD_GetLowBalanceType(threshold_type));
}
STATUS VIDEOGUARD_GetCardAuthorisationStatus(UBYTE *card_authorised)
{
    return (GetInstance<AppEngine_csprofileMock>().VIDEOGUARD_GetCardAuthorisationStatus(card_authorised));
}
STATUS ENGAPIContextGetPrimaryContextID(CONTEXT_ID *context_id)
{
    return (GetInstance<AppEngine_csprofileMock>().ENGAPIContextGetPrimaryContextID(context_id));
}
STATUS ENGAPIVideoguardGetCAStatus(CONTEXT_ID context_id, VIDEOGUARD_CA_STATUS *ca_status)
{
    return (GetInstance<AppEngine_csprofileMock>().ENGAPIVideoguardGetCAStatus(context_id, ca_status));
}
STATUS VIDEOGUARD_GetCARegionData(UBYTE region_block_index, UBYTE **region_data_block)
{
    return (GetInstance<AppEngine_csprofileMock>().VIDEOGUARD_GetCARegionData(region_block_index, region_data_block));
}
BOOLEAN TIMEUTIL_IsTimerRunning(TIMEUTIL_TIMER *timer)
{
    return (GetInstance<AppEngine_csprofileMock>().TIMEUTIL_IsTimerRunning(timer));
}
STATUS APIEnquireSTBIdentityEx(STB_IDENTITY_EX *identity_ex)
{
    return (GetInstance<AppEngine_csprofileMock>().APIEnquireSTBIdentityEx(identity_ex));
}
