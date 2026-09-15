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
 * @file csprofile_test_support.c
 * @brief Test support translation unit for csprofile.c L1 tests.
 *
 * This file includes csprofile.c directly in this translation unit so that
 * CSPROFILE_ResetForTest() can access csprofile.c's file-scope statics (the
 * module globals f_master_profile_data, f_cs_profile_data_status,
 * f_applicable_profile_ids, the timer handles, etc.) and static helpers to
 * reset module state without modifying the production source.
 *
 * It is compiled INSTEAD OF the production csprofile.c (see CMakeLists.txt).
 * Because the reset helper lives in the same translation unit as the included
 * source, the file-scope statics are directly visible to it -- no "#define
 * static" trick is required.
 */

#define CSPROFILE_HandleCardStatus CSPROFILE_HandleCardStatus_Impl
#include "../../../../engine/AppEngine/code/channelsegmentation/code/csprofile.c"  /* NOLINT */
#undef CSPROFILE_HandleCardStatus

#include <string.h>

/**
 * @brief Reset the csprofile module globals to their initial values.
 *
 * Called from the test fixture SetUp() and TearDown() to ensure complete
 * test isolation without reaching into private struct definitions or
 * touching the production source file.
 *
 * Active timers are cancelled before zeroing to avoid leaving pending
 * callbacks pointing at reset state in the shared L1 executable.
 */
void CSPROFILE_ResetForTest(void)
{
    if (TIMEUTIL_IsTimerRunning(&f_vg_attribute_update_handler_timer))
    {
        TIMEUTIL_ClearTimer(&f_vg_attribute_update_handler_timer);
    }
    if (TIMEUTIL_IsTimerRunning(&f_iterative_wait_handle_timer))
    {
        TIMEUTIL_ClearTimer(&f_iterative_wait_handle_timer);
    }
    if (NULL != f_master_profile_data.profile_attribute_data)
    {
        FreeProfileDataMem();
    }
    memset(&f_attribute_info, 0, sizeof(f_attribute_info));
    memset(&f_applicable_profile_ids, 0, sizeof(f_applicable_profile_ids));
    memset(&f_master_profile_data, 0, sizeof(f_master_profile_data));
    f_cs_profile_data_status = CS_PROFILE_DATA_STATUS_NOT_AVAILABLE;
    f_profile_update_status = CS_PROFILE_STATUS_NONE;
    memset(&f_vg_attribute_update_handler_timer, 0, sizeof(f_vg_attribute_update_handler_timer));
    memset(&f_iterative_wait_handle_timer, 0, sizeof(f_iterative_wait_handle_timer));
    f_profile_id_counter = 0;
    f_ap_profile_id_counter = 0;
    f_refresh_ap_list = TRUE;
}

/**
 * @brief Read-only accessors for csprofile module state.
 *
 * Let the L1 tests assert on the parse outcome (number of parsed profiles,
 * data status and update status) after driving CSPROFILE_GenerateProfileIdList()
 * with crafted binary, without reaching into the private struct definitions in
 * csprofile.c.
 */
USHORT CSPROFILE_GetNumProfilesForTest(void)
{
    return f_master_profile_data.num_profiles;
}

int CSPROFILE_GetDataStatusForTest(void)
{
    return (int)f_cs_profile_data_status;
}

int CSPROFILE_GetUpdateStatusForTest(void)
{
    return (int)f_profile_update_status;
}

void CSPROFILE_SetUpdateStatusForTest(int update_status)
{
    f_profile_update_status = (CS_PROFILE_UPDATE_STATUS)update_status;
}
