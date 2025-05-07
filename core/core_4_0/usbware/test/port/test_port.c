/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include "test_port.h"
#include <test.h>

DEC_TEST(port_suite)
{
    TEST_TRY(TEST_PORT_MEM_SUITE);
    TEST_TRY(TEST_PORT_STDLIB_SUITE);
    TEST_TRY(TEST_PORT_SYNC_SUITE);
    return UWE_OK;
}

