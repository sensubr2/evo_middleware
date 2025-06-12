/*
 * Copyright (c) 2013: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: HlsVodPositioningTests.h 7567 2013-10-11 07:01:49Z casadoma $
 */

#ifndef __HLS_LIVE_POSITIONING_TESTS_H__
#define __HLS_LIVE_POSITIONING_TESTS_H__

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "BufferReceiverTest.h"

namespace abr {
namespace network_tests {

class HlsLivePositioningTests : public BufferReceiverNetworkInteractionTest {

    struct ObservableCallbacks : public virtual ObservableEndOfAssetCallbackHandler,
                                 public virtual ObservableReviewBufferExpiringCallbackHandler,
                                 public virtual ObservableStartOfAssetDownloadCallbackHandler,
                                 public virtual ObservableAssetDetailChangeCallbackHandler{
    };



    abr::BaseSystemCounter &replaceStubSystemCounter() {
        //Drop the system counter into the callbacks to allow statistic reporting
        m_observableCallbacksHandler.setSystemCounter(*m_testDownloaderType);
        return *m_testDownloaderType;
    }
    abr::test::BufferReceiverCallbackHandler &replaceStubCallbacks() {
        return m_observableCallbacksHandler;
    }
    void initialiseConfiguration(ABR_SESSION_CONFIG &config) {
        config._enableVirtualLivePoint = 1;
    }


protected:
    ObservableCallbacks m_observableCallbacksHandler;

};


}
}

#endif

#endif // __HLS_LIVE_POSITIONING_TESTS_H__
