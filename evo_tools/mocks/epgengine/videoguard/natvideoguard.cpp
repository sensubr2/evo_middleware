/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the
 * terms of the licence that you have entered into with Synamedia
 * Limited. Use of this material without an express license from
 * Synamedia Limited shall be an infringement of copyright and any
 * other intellectual property rights that may be incorporated with
 * this material.
 */

/**
 * ============================
 * natvideoguard.cpp
 * ============================
 *
 * @brief This file contains the Mock implementation for GTest L1 Test
 *        cases for the FEATURE_FP_MONITORING additions to
 *        natvideoguard.c (EVOLUTION-321).
 *
 *        The genuine external dependencies of the functions under test
 *        (ENGAPIRegisterFPMonitorSanctionOSDHandler,
 *        ENGAPIFPMonitorClearSanctionState, and
 *        NatCallVoidMethodNParams) delegate to the GMock class so
 *        tests can EXPECT_CALL on them.
 *
 *        NatGetObjClass / NatGetMethodID / NatSetPersistObject /
 *        NatClearPersistObject are already defined by natqrcode.cpp
 *        (shared NAT JNI helpers); they are not redefined here.
 *
 *        All remaining external functions called by the pre-existing,
 *        out-of-scope natvideoguard.c functionality are provided as
 *        plain no-op linker stubs — they are never invoked by these
 *        tests.
 */

#include "natvideoguardMock.h"

extern "C" {

/* ------------------------------------------------------------------ */
/* Genuine external dependencies of the functions under test           */
/* ------------------------------------------------------------------ */
void ENGAPIRegisterFPMonitorSanctionOSDHandler(FPMonitorSanctionOSDHandler handler)
{
    GetInstance<epgEngine_natvideoguardMock>()
        .ENGAPIRegisterFPMonitorSanctionOSDHandler(handler);
}

void ENGAPIFPMonitorClearSanctionState(void)
{
    GetInstance<epgEngine_natvideoguardMock>().ENGAPIFPMonitorClearSanctionState();
}

/* CALL_VOID_METHOD_NPARAMS expands to this variadic function.
 * NotifyJava_FPSanctionOSD always passes exactly one jint argument,
 * so the first variadic argument is extracted and forwarded to the
 * mock as a fixed-arity call that tests can EXPECT_CALL on. */
void NatCallVoidMethodNParams(void *env, void *meth, jobject obj, int flags,
    int num, ...)
{
    jint arg0 = 0;

    if (num >= 1)
    {
        va_list ap;
        va_start(ap, num);
        arg0 = (jint)va_arg(ap, int);
        va_end(ap);
    }

    GetInstance<epgEngine_natvideoguardMock>()
        .NatCallVoidMethodNParams(env, meth, obj, flags, num, arg0);
}

/* ------------------------------------------------------------------ */
/* Plain no-op linker stubs for the pre-existing natvideoguard.c       */
/* functionality (never invoked by the FEATURE_FP_MONITORING tests).   */
/* ------------------------------------------------------------------ */
STATUS ENGAPIBlockedOverrideBlocking() { return ERROR; }
STATUS ENGAPIContextGetPrimaryContextID() { return ERROR; }
STATUS ENGAPIGetExpirationDateFromCAServiceId() { return ERROR; }
STATUS ENGAPIVideoGuardGetFutureEventLocator() { return ERROR; }
STATUS ENGAPIVideoguardCancelFutureEventEnquiryFECM() { return ERROR; }
void   ENGAPIVideoguardFinishCaCardChain() {}
STATUS ENGAPIVideoguardFutureEventEnquiry() { return ERROR; }
STATUS ENGAPIVideoguardFutureEventEnquiryFECM() { return ERROR; }
STATUS ENGAPIVideoguardGetBouquetID() { return ERROR; }
STATUS ENGAPIVideoguardGetCAMessageNumberFromProblem() { return ERROR; }
STATUS ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber() { return ERROR; }
void   ENGAPIVideoguardGetCAMsgNumber() {}
STATUS ENGAPIVideoguardGetCARegionBlockProperty() { return ERROR; }
void   ENGAPIVideoguardGetCAStatus() {}
STATUS ENGAPIVideoguardGetCASubscriptionMonitoringStatus() { return ERROR; }
STATUS ENGAPIVideoguardGetCASubscriptionStatus() { return ERROR; }
STATUS ENGAPIVideoguardGetCardStatus() { return ERROR; }
STATUS ENGAPIVideoguardGetComponentViewingProblem() { return ERROR; }
STATUS ENGAPIVideoguardGetCountryAndRegion() { return ERROR; }
STATUS ENGAPIVideoguardGetCurrencyID() { return ERROR; }
STATUS ENGAPIVideoguardGetImageVersionInSmartCard() { return ERROR; }
STATUS ENGAPIVideoguardGetLowBalanceBmailReadStatus() { return ERROR; }
STATUS ENGAPIVideoguardGetOPPVEventIdentifier() { return ERROR; }
STATUS ENGAPIVideoguardGetOPPVEventPriceInfo() { return ERROR; }
STATUS ENGAPIVideoguardGetOPPVTable() { return ERROR; }
STATUS ENGAPIVideoguardGetPPVSeries() { return ERROR; }
STATUS ENGAPIVideoguardGetPriceStringFromToken() { return ERROR; }
STATUS ENGAPIVideoguardGetServiceBitmapBlock() { return ERROR; }
STATUS ENGAPIVideoguardGetSmartCardPairedStatus() { return ERROR; }
ULONG  ENGAPIVideoguardGetSubscriptionEndDate() { return 0; }
STATUS ENGAPIVideoguardGetSubscriptionExpirationParams() { return ERROR; }
STATUS ENGAPIVideoguardGetSubscriptionExpiryInfo() { return ERROR; }
BOOLEAN ENGAPIVideoguardGetTPFTASubscriptionStatus() { return BFALSE; }
STATUS ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber() { return ERROR; }
STATUS ENGAPIVideoguardGetZipCode() { return ERROR; }
STATUS ENGAPIVideoguardInitiateCACallback() { return ERROR; }
BOOLEAN ENGAPIVideoguardIsCardActivated() { return BFALSE; }
STATUS ENGAPIVideoguardIsCurrentServiceComponentScrambled() { return ERROR; }
BOOLEAN ENGAPIVideoguardIsXtvSupported() { return BFALSE; }
BOOLEAN ENGAPIVideoguardOverrideParentalRating() { return BFALSE; }
STATUS ENGAPIVideoguardReadCARegionBlock() { return ERROR; }
STATUS ENGAPIVideoguardReadExtDiagData() { return ERROR; }
void   ENGAPIVideoguardRegisterCAStatusHandler() {}
void   ENGAPIVideoguardRegisterCASystemHandler() {}
void   ENGAPIVideoguardRegisterSEHandler() {}
void   ENGAPIVideoguardRegisterVGStatusHandler() {}
void   ENGAPIVideoguardRegisterWatermarkEvent() {}
void   ENGAPIVideoguardRegistertProximityEnforcementHandler() {}
STATUS ENGAPIVideoguardSetBouquetID() { return ERROR; }
STATUS ENGAPIVideoguardSetCountryAndRegion() { return ERROR; }
void   ENGAPIVideoguardSetExpirationDetailsViewed() {}
STATUS ENGAPIVideoguardSetLowBalanceBmailAsRead() { return ERROR; }
STATUS ENGAPIVideoguardSetWhitelistedFTAServices() { return ERROR; }
void   ENGAPIVideoguardStartCaCardChain() {}
STATUS ENGAPIVideoguardVerifyPassword() { return ERROR; }
XSTATUS ENGAPIXTVEIMSetExPurchaseData() { return XSTATUS_ERROR; }
STATUS NATLOCATOR_DeSerialiseLocatorArray() { return ERROR; }
void JavaByteArrayToCUBYTEArray() {}
void JavaStringToCUBYTEArray() {}

}  /* extern "C" */
