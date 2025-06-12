/*
 * Copyright (c) Synamedia. All rights reserved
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
