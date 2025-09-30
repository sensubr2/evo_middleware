/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_TEST_EVENTLOOP_H
#define SII_TEST_EVENTLOOP_H

SII_BEGIN_C_LINKAGE

struct EventLoopFixture_ {
    utFTestFixture fBase;
    nivFEventLoop *fEventLoop;
    sii_int fLastError;
    jsbFException *fLastException;
    sii_int fLastCount;
    sii_int fMemoryCrisisFlag;
    sii_int fCrisisRecoveryCount;
    sii_int fTaskCount;
};
typedef struct EventLoopFixture_ EventLoopFixture;

void EventLoopFixture_Run(EventLoopFixture *self);

SII_END_C_LINKAGE

#endif
