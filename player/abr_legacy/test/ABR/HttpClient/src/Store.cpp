/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "Store.h"
#include "HttpTestControls.h"
#include "PortableObjects.h"

int g_throttlingFlags = ABR_TEST_HTTP_THROTTLING_DISABLED;

extern "C" {

long _brLimit = 0;

void throttle(const unsigned long amountAcquired) {
    if(g_throttlingFlags == ABR_TEST_HTTP_THROTTLING_ENABLED) {
        if(_brLimit > 0) {
            /* This doesn't take into account how long the actual transfer took ... */
            abr::porting::sleep(amountAcquired * 8 / _brLimit);
        }
    }
}

void TestEnableHttpThrottling(int flags) {
    g_throttlingFlags = flags;
}

}
