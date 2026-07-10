/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * natvideoguardMock.h
 *
 * Mock header for the L1 tests of the FP monitoring (EVOLUTION-321)
 * additions to natvideoguard.c:
 *   - NATVIDEOGUARD_natSetFPSanctionOSDListener
 *   - NotifyJava_FPSanctionOSD
 *   - NATVIDEOGUARD_natFPMonitorClearSanctionState
 *
 * Only the genuine external dependencies these three functions call
 * are represented as MOCK_METHOD entries so the tests can EXPECT_CALL
 * on them:
 *   - EPGAPIRegisterFPMonitorSanctionOSDHandler,
 *     ENGAPIFPMonitorClearSanctionState and NatCallVoidMethodNParams
 *     are mocked directly in this header/epgEngine_natvideoguardMock.
 *   - NatGetObjClass / NatGetMethodID / NatSetPersistObject /
 *     NatClearPersistObject are the SAME genuine stdvm NAT JNI helper
 *     functions already mocked (and linked) by the natqrcode L1 suite
 *     (evo_tools/mocks/epgengine/qrcode/natqrcodeMock.h /
 *     natqrcode.cpp). Because every epgengine L1 test suite is linked
 *     into a single test executable, these symbols must only be
 *     defined ONCE. Rather than inventing a second, conflicting
 *     definition, this suite reuses the existing natqrcode mock class
 *     for those specific calls (see natvideoguardTest.cpp), exactly as
 *     instructed: "reuse the SAME existing mock approach/headers used
 *     by natqrcode ... rather than inventing new ones".
 *
 * All of the remaining external functions natvideoguard.c calls
 * (from its large amount of pre-existing, out-of-scope functionality)
 * are provided as plain linker stubs in natvideoguard.cpp - they are
 * never invoked by these tests and therefore do not need MOCK_METHOD
 * treatment.
 */

#ifndef NATVIDEOGUARD_MOCK_HEADER
#define NATVIDEOGUARD_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Include the stub header providing all type/macro definitions needed
 * to compile natvideoguard.c for L1 testing. */
#include "natvideoguard_stub.h"

/* Function prototypes for the natvideoguard.c functions under test
 * (expanded from the NATVIDEOGUARD_* macros in natvideoguard.h). */
NATEXPORT void NATCALL
Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
    NatEnv *env, jclass thisClass, jobject callbackObject);

NATEXPORT void NATCALL
Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natFPMonitorClearSanctionState(
    NatEnv *env, jclass thisClass);

STATUS NotifyJava_FPSanctionOSD(UBYTE auto_tune_time);

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class epgEngine_natvideoguardMock : public EvoModuleMock
{
public:
    virtual ~epgEngine_natvideoguardMock() {}

    epgEngine_natvideoguardMock() {}

    /* Mock methods for the FP monitoring external API dependencies */
    MOCK_METHOD(void, EPGAPIRegisterFPMonitorSanctionOSDHandler,
        (FPMonitorSanctionOSDHandler handler), ());
    MOCK_METHOD(void, ENGAPIFPMonitorClearSanctionState, (), ());

    /* NOTE: NatGetObjClass / NatGetMethodID / NatSetPersistObject /
     * NatClearPersistObject are NOT mocked in this class. They are the
     * same genuine stdvm NAT JNI helper functions already defined (and
     * MOCK_METHOD'd) by epgEngine_natqrcodeMock; see
     * natvideoguardTest.cpp for how the two mock classes are combined
     * for this suite's fixture. */

    /* Mock method used to observe the CALL_VOID_METHOD_NPARAMS
     * invocation made by NotifyJava_FPSanctionOSD. The variadic
     * argument list is collapsed to a single jint (the only value
     * NotifyJava_FPSanctionOSD ever passes) by the wrapper in
     * natvideoguard.cpp. */
    MOCK_METHOD(void, NatCallVoidMethodNParams,
        (void *env, void *meth, jobject obj, int flags, int num, jint arg0), ());
};

#endif /* NATVIDEOGUARD_MOCK_HEADER */
