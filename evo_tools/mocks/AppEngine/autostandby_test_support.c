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
 * @file autostandby_test_support.c
 * @brief Test support translation unit for autostandby.c L1 tests.
 *
 * This file uses the "#define static" trick to expose the file-scope static
 * variables of autostandby.c so they can be reset between test cases without
 * modifying the production source.
 *
 * It is compiled INSTEAD OF the production autostandby.c (see CMakeLists.txt).
 * The production source is included here via #include so it is still compiled
 * as part of this translation unit — the only difference is that its internal
 * statics become externally linkable for the duration of this TU.
 */

/* Make file-scope 'static' variables visible to ENGAPIAutoStandbyResetForTest.
 * All headers pulled in by autostandby.c are processed with static=nothing,
 * but in practice they contain only declarations/typedefs (no static
 * definitions), so this is safe. */
#define static
#include "../../../engine/AppEngine/code/autostandby.c"  /* NOLINT */

#undef static

#include <string.h>

/**
 * @brief Reset all autostandby module statics to their initial values.
 *
 * Called from the test fixture SetUp() (and explicitly in TC2) to ensure
 * complete test isolation without touching the production source file.
 */
void ENGAPIAutoStandbyResetForTest(void)
{
    f_auto_standby_init_flag             = FALSE;
    f_auto_standby_random_dur            = 0;
    f_auto_standby_random_timer_id       = 0;
    f_action_pending_on_standby_key_press = FALSE;

    memset(&f_auto_standby_control, 0, sizeof(f_auto_standby_control));
    f_auto_standby_control.current_state  = AUTO_STANDBY_INVALID_STATE;
    f_auto_standby_control.previous_state = AUTO_STANDBY_INVALID_STATE;

    memset(&f_auto_standby_timer, 0, sizeof(f_auto_standby_timer));

#ifdef FEATURE_AUTO_STANDBY_REBOOT
    f_last_ce_bit_value = 0;
#endif
}
