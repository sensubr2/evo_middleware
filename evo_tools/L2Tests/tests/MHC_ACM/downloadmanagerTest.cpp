/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Source file under test: engine/MHC_ACM/appstore/code/downloadmanager.c
 *
 * L2 component integration tests for downloadmanager.c.
 * Covers:
 *   - DownloadManager_SetEventHandler
 *   - DownloadManager_SetComponetHandler
 *
 * All MHC_ACM appstore source files are compiled as real code (see src.mk).
 * External dependencies are mocked via MHC_ACMMultiMock (MHC_ACMTest.h).
 * No same-component functions are mocked.
 */

#include "MHC_ACMTest.h"

using namespace testing;

/*
 * DownloadManager_SetEventHandler tests
 *
 * The function simply stores the function-pointer and returns OK.
 * No external API calls are made, so no mock expectations are needed.
 */

/* Test case 1 */
TEST_F(MHC_ACMComponentTest,
    DownloadManager_SetEventHandler_ValidHandlerTestPositive)
{
    STATUS(*handler)(ULONG, void *) = [](ULONG, void *) -> STATUS {
        return OK;
    };

    STATUS ret = DownloadManager_SetEventHandler(handler);

    EXPECT_EQ(ret, OK);
}

/* Test case 2 */
TEST_F(MHC_ACMComponentTest,
    DownloadManager_SetEventHandler_NullHandlerTestPositive)
{
    STATUS ret = DownloadManager_SetEventHandler(NULL);

    EXPECT_EQ(ret, OK);
}

/* Test case 3 */
TEST_F(MHC_ACMComponentTest,
    DownloadManager_SetComponetHandler_ValidHandlerTestPositive)
{
    STATUS(*handler)(ULONG, void *) = [](ULONG, void *) -> STATUS {
        return OK;
    };

    STATUS ret = DownloadManager_SetComponetHandler(handler);

    EXPECT_EQ(ret, OK);
}

/* Test case 4 */
TEST_F(MHC_ACMComponentTest,
    DownloadManager_SetComponetHandler_NullHandlerTestPositive)
{
    STATUS ret = DownloadManager_SetComponetHandler(NULL);

    EXPECT_EQ(ret, OK);
}
