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
 * @file channelsegmentation_test_support.c
 * @brief Test support translation unit for channelsegmentation.c L1 tests.
 *
 * This file includes channelsegmentation.c directly in this translation unit
 * so that CHANNELSEGMENTATION_ResetForTest() can access its file-scope statics
 * (notably the module globals f_bootup_cs_generate_list, f_tune_callback_timer,
 * f_tune_callback_timer_running, f_original_serv_loc and f_tuneback_listener)
 * to reset module state without modifying the production source.
 *
 * It is compiled INSTEAD OF the production channelsegmentation.c (see
 * CMakeLists.txt). Because the reset helper lives in the same translation unit
 * as the included source, the file-scope statics are directly visible to it --
 * no "#define static" trick is required.
 */

#include "../../../../engine/AppEngine/code/channelsegmentation/code/channelsegmentation.c"  /* NOLINT */

#include <string.h>

/**
 * @brief Reset the channelsegmentation module globals to their initial values.
 *
 * Called from the test fixture SetUp() and TearDown() to ensure complete
 * test isolation without reaching into private struct definitions or
 * touching the production source file.
 *
 * Any active tune-back timer is cancelled before zeroing to avoid leaving
 * pending callbacks pointing at reset state in the shared L1 executable.
 */
void CHANNELSEGMENTATION_ResetForTest(void)
{
    if (f_tune_callback_timer_running)
    {
        TIMEUTIL_ClearTimer(&f_tune_callback_timer);
    }
    f_bootup_cs_generate_list = TRUE;
    /* Zero unconditionally to restore the {0, NULL, NULL} initial state,
     * regardless of what the mocked TIMEUTIL_ClearTimer leaves in the struct. */
    memset(&f_tune_callback_timer, 0, sizeof(f_tune_callback_timer));
    f_tune_callback_timer_running = FALSE;
    memset(&f_original_serv_loc, 0, sizeof(f_original_serv_loc));
    f_tuneback_listener = NULL;
}
