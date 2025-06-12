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
 * $Id: BufferReceiverTest.h 9995 2014-07-23 09:48:57Z casadoma $
 */

#ifndef __BUFFER_RECEIVER_TEST_H__
#define __BUFFER_RECEIVER_TEST_H__

#include "gtest/gtest.h"

#include "BandwidthPolicySnooper.h"
#include "BufferReceiver.h"
#include "BufferReceiverCallbackHandler.h"
#include "ChunkPreprocessorStub.h"
#include "ContentDownloaderStub.h"
#include "DeliveryClock.h"
#include "DeliveryMode.h"
#include "DeliveryQueueStub.h"
#include "DownloadableSegment.h"
#include "DownloadFromExpectations.h"
#include "Segmenter.h"
#include "TrivialPreprocessor.h"

namespace abr {
namespace network_tests {


/**
 * Defeat the NotAllocatable base class with this wrapper to allocate on the heap.
 */
template<typename T>
class NotAllocatableWrapper : private abr::porting::noncopyable {
public:
    NotAllocatableWrapper() : m_contained(0) {
    }
    template<typename T1>
    NotAllocatableWrapper(T1 &t) : m_contained(t) {
    }
    operator T &() {
        return m_contained;
    }
private:
    T m_contained;
};


/**
 * @brief The ISleeperObserver class
 *
 */


class ObservableSleeper;
class ISleeperObserver {
public:
    ISleeperObserver(ObservableSleeper& observable);
    virtual bool sleep(const unsigned long timeoutMs) = 0;
    virtual ~ISleeperObserver();
private:
    ObservableSleeper& m_observable;
};


/**
 * @brief The ObservableSleeper class
 *  stub for InterruptibleSleep to avoid sleeping
 *  in the execution of the unitTest it also can notify
 *  to an ISleeperObserver that a sleep has been called.
 */
class ObservableSleeper: public InterruptibleSleepBase {
    friend class ISleeperObserver;
public:
    ObservableSleeper(): m_observer(NULL) {

    }

    virtual bool sleep(const unsigned long timeoutMs) {
        bool ret = true;
        if (NULL != m_observer) {
            return m_observer->sleep(timeoutMs);
        }
        return ret;
    }
    virtual void interrupt() {
    }


private:
    void attachObserver(ISleeperObserver* o) {
        if ( NULL == m_observer ) {
            m_observer = o;
        } else {
            LOG_WARNING("ObservableSleeper already has an active observer, this new one will not be attached "
                        " ObservableSleeper is supposed to be observed only by one observer");
        }
    }

    void detachCurrentObserver() {
        if ( NULL != m_observer ) {
            m_observer = NULL;
        } else {
            LOG_WARNING("ObservableSleeper already has dettached the current observer "
                        " ObservableSleeper is supposed to be observed only by one observer");
        }
    }
    ISleeperObserver* m_observer;
};


/**
 * Allow the test to be called for status notification.
 */
class IStatusNotificationObserver{
public:
    virtual void handleStatusNotification(const ABR_STATUS status)=0;
    virtual ~IStatusNotificationObserver(){}
};
/**
 * @brief The ObservableStatusNotificationCallbackHandler struct
 * Susbtitutes the default callbackhandler an notifies the observer if the
 * when an status notification callback is Done.
 */
struct ObservableStatusNotificationCallbackHandler : public virtual abr::test::BufferReceiverCallbackHandler{
    ObservableStatusNotificationCallbackHandler(IStatusNotificationObserver* observer = NULL):m_StatusObserver(observer){
    }
    void handleStatusNotification(const ABR_STATUS status){
        if (NULL != m_StatusObserver.get()){
            m_StatusObserver->handleStatusNotification(status);
        }
        abr::test::BufferReceiverCallbackHandler::handleStatusNotification(status);
    }
    porting::auto_ptr<IStatusNotificationObserver> m_StatusObserver;
};


/**
 * Allow the test to be called for EndOfAssetDownload notification.
 */
class IEndOfAssetObserver{
public:
  virtual void handleEndOfAssetDownload() = 0;
    virtual ~IEndOfAssetObserver(){}
};
/**
 * @brief The ObservableEndOfAssetCallbackHandler struct
 * Susbtitutes the default callbackhandler an notifies the observer if the
 * when an EndOfAsset notification callback is Done.
 */
struct ObservableEndOfAssetCallbackHandler : virtual public abr::test::BufferReceiverCallbackHandler{
    ObservableEndOfAssetCallbackHandler(IEndOfAssetObserver* observer = NULL):m_EnOfAssetObserver(observer){
    }
    void handleEndOfAssetDownload() {
        if (NULL != m_EnOfAssetObserver.get()){
            m_EnOfAssetObserver->handleEndOfAssetDownload();
        }
        abr::test::BufferReceiverCallbackHandler::handleEndOfAssetDownload();
    }
    porting::auto_ptr<IEndOfAssetObserver> m_EnOfAssetObserver;
};



/**
 * Allow the test to be called for ReviewBufferExpiring notification.
 */
class IReviewBufferExpiringObserver{
public:
  virtual void handleReviewBufferExpiring(const unsigned long expiringInMs) = 0;
    virtual ~IReviewBufferExpiringObserver(){}
};
/**
 * @brief The ObservableEndOfAssetCallbackHandler struct
 * Susbtitutes the default callbackhandler an notifies the observer if the
 * when an EndOfAsset notification callback is Done.
 */
struct ObservableReviewBufferExpiringCallbackHandler : public virtual abr::test::BufferReceiverCallbackHandler{
    ObservableReviewBufferExpiringCallbackHandler(IReviewBufferExpiringObserver* observer = NULL):m_ReviewBufferObserver(observer){
    }
    void handleReviewBufferExpiring(const unsigned long expiringInMs) {
        if (NULL != m_ReviewBufferObserver.get()){
            m_ReviewBufferObserver->handleReviewBufferExpiring(expiringInMs);
        }
        abr::test::BufferReceiverCallbackHandler::handleReviewBufferExpiring(expiringInMs);
    }
    porting::auto_ptr<IReviewBufferExpiringObserver> m_ReviewBufferObserver;
};


/**
 * Allow the test to observe statistics handling.
 */
class IStatisticsObserver {
public:
    virtual void handleStatistics(const ABR_FEEDBACK_DETAIL &feedback) = 0;
    virtual ~IStatisticsObserver(){}
};
/* @brief The ObservableStatisticsCallbackHandler struct
 * Substitutes the default callbackhandler and notifies the observer
 * when the statistics callback is done.
 */
struct ObservableStatisticsCallbackHandler : public virtual abr::test::BufferReceiverCallbackHandler {
    ObservableStatisticsCallbackHandler(IStatisticsObserver* observer = NULL) : m_StatisticsObserver(observer) {
    }
    void handleStatistics(ABR_FEEDBACK_DETAIL &feedback) {
        if (NULL != m_StatisticsObserver.get()) {
            m_StatisticsObserver->handleStatistics(feedback);
        }
        // call base version for stats output
        abr::test::BufferReceiverCallbackHandler::handleStatistics(feedback);
    }
    porting::auto_ptr<IStatisticsObserver> m_StatisticsObserver;
};



/**
 * Allow the test to observe StartOfAssetDownload.
 */
class IStartOfAssetDownloadObserver {
public:
    virtual void handleStartOfAssetDownload(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable=0) = 0;
    virtual ~IStartOfAssetDownloadObserver(){}
};
/* @brief The ObservableStartOfAssetDownloadCallbackHandler struct
 * Substitutes the default callbackhandler and notifies the observer
 * when StartOfAssetDownload callback is done.
 */
struct ObservableStartOfAssetDownloadCallbackHandler : public virtual abr::test::BufferReceiverCallbackHandler {
    ObservableStartOfAssetDownloadCallbackHandler(IStartOfAssetDownloadObserver* observer = NULL) :
        m_StartOfAssetDownloadObserver(observer) {
    }
   virtual void handleStartOfAssetDownload(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable=0){
        if (NULL != m_StartOfAssetDownloadObserver.get()) {
            m_StartOfAssetDownloadObserver->handleStartOfAssetDownload(assetType,assetDurationMs);
        }
    }
    porting::auto_ptr<IStartOfAssetDownloadObserver> m_StartOfAssetDownloadObserver;
};



/**
 * Allow the test to observe AssetDetailChange.
 */
class IAssetDetailChangeObserver {
public:
    virtual void handleAssetDetailChange(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable=0) = 0;
    virtual ~IAssetDetailChangeObserver(){}
};
/* @brief The ObservableStartOfAssetDownloadCallbackHandler struct
 * Substitutes the default callbackhandler and notifies the observer
 * when AssetDetailChange callback is done.
 */
struct ObservableAssetDetailChangeCallbackHandler : public virtual abr::test::BufferReceiverCallbackHandler {
    ObservableAssetDetailChangeCallbackHandler(IAssetDetailChangeObserver* observer = NULL) :
        m_AssetDetailChangeObserver(observer) {
    }
   virtual void handleAssetDetailChange(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable=0) {
        if (NULL != m_AssetDetailChangeObserver.get()) {
            m_AssetDetailChangeObserver->handleAssetDetailChange(assetType,assetDurationMs, trickModeAvailable);
        }
    }
    porting::auto_ptr<IAssetDetailChangeObserver> m_AssetDetailChangeObserver;
};



/**
 * Allow the test to be called for ContentRetrievalError notification.
 */
class IContentRetrievalErrorObserver{
public:
    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus) = 0;
    virtual ~IContentRetrievalErrorObserver(){}
};
/**
 * @brief The ObservableContentRetrievalErrorObserverCallbackHandler struct
 * Susbtitutes the default callbackhandler an notifies the observer
 * when an handleContentRetrievalError notification callback is called.
 */
struct ObservableContentRetrievalErrorObserverCallbackHandler : public virtual abr::test::BufferReceiverCallbackHandler{
    ObservableContentRetrievalErrorObserverCallbackHandler(IContentRetrievalErrorObserver* observer = NULL):m_ContentRetrievalErrorObserver(observer){
    }
    RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus) {
        RETRIEVAL_ERROR_ACTION action;
        if (NULL != m_ContentRetrievalErrorObserver.get()){
            action = m_ContentRetrievalErrorObserver->handleContentRetrievalError(abrStatus);
        } else {
            action = abr::test::BufferReceiverCallbackHandler::handleContentRetrievalError(abrStatus);
        }
        return action;
    }
    porting::auto_ptr<IContentRetrievalErrorObserver> m_ContentRetrievalErrorObserver;
};





/**
 * Basic fixture that sets up a BufferReceiver and all dependencies for testing.
 */
template<typename ChunkPreprocessorType, typename ContentDownloaderType>
class BufferReceiverBasicFixture : public ::testing::Test, virtual public abr::stubs::BandwidthPolicySnooper::Callback, public abr::ChunkSegmenterProvider {
public:

    BufferReceiverBasicFixture() {

    }
    /**
     * Create all objects needed for testing BufferReceiver
     */
    virtual void SetUp() { 
        m_systemCounter.reset(new NotAllocatableWrapper<abr::SystemCounter>);
        ::memset(&m_sessionConfig, 0, sizeof(ABR_SESSION_CONFIG));
        initialiseConfiguration(m_sessionConfig);
        m_segmenter.reset(new abr::deliverer::paced::Segmenter(iso13818_1::PCR().fromMilliseconds(m_sessionConfig._delayStartMs)));
        m_testDownloaderType.reset(new ContentDownloaderType);
        m_chunkPreprocessor.reset(new ChunkPreprocessorType(replaceStubCallbacks(), m_streamStatistics,m_deliveryMode));
        m_deliveryClock.reset(new NotAllocatableWrapper<abr::deliverer::DeliveryClock>(replaceStubSystemCounter()));
        m_bandwidthPolicy.reset(new abr::stubs::BandwidthPolicySnooper(replaceStubSystemCounter(), *m_deliveryClock, m_sessionConfig, false, *this));
        m_testDownloaderType->setBandwidthPolicy(*m_bandwidthPolicy);
        m_testDownloaderType->setDeliveryClock(*m_deliveryClock);
        
        //Drop the system counter into the callbacks to allow statistic reporting
        replaceStubCallbacks().setSystemCounter(replaceStubSystemCounter());

        m_contentDownloader.reset(
            new abr::ContentDownloader(
                this, 
                *m_testDownloaderType,
                replaceStubSystemCounter(), 
                0, 
                0, 
                *m_bandwidthPolicy,
                10));
        m_testDownloaderType->setDeliveryMode(m_deliveryMode);
        m_bufferReceiver = getBufferReceiver();
        m_testDownloaderType->setBufferReceiver(*m_bufferReceiver);
        m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING,false);
    }
    /**
     * Allows derived fixture to set specific configuration options.
     */
    virtual void initialiseConfiguration(ABR_SESSION_CONFIG &config) {
    }
    /**
     * Allows derived fixture to replace the basic stub system counter with something else.
     */
    virtual abr::BaseSystemCounter &replaceStubSystemCounter() {
        return *m_systemCounter;
    }

    /**
     * Allows derived fixture to replace the basic stub callbacks with something else.
     */
    virtual abr::test::BufferReceiverCallbackHandler &replaceStubCallbacks() {
        return m_callbacks;
    }

    /**
     * Trigger a collection of stats for audit purposes.
     */
    virtual void snoopedSubchannelRequested() {
        m_streamStatistics.exposeStats(&static_cast<abr::DelivererCallback &>(replaceStubCallbacks()));
    }
    /**
     * Use snooper to set buffer duration on statistics (usually done by deliverer)
     */
    virtual void snoopedSetBufferDuration(const DurationMs bufferDuration) {
        m_streamStatistics.setBufferDuration(bufferDuration);
    }
    virtual ChunkSegmenter &getSplitter() {
        return *m_segmenter;
    }

	/**
	 * Modified BufferReceiver object to prevent unnecessarily long test execution.
	 */
    /**
     * @brief The NotifyShutDownDone struct
     * functor to be executed on ShutDown
     */
    struct NotifyShutDownDone {
        virtual void operator()() = 0;
    };

	class BufferReceiverNoWait : public BufferReceiver {
	public:
		BufferReceiverNoWait(
			ABR_SESSION session,
			BaseSystemCounter &systemCounter,
			ReceiverCallback &callback,
			BaseBandwidthPolicy &bandwidthPolicy,
			ContentDownloader &contentDownloader,
			BaseChunkPreprocessor &chunkPreprocessor,
			BaseDeliveryQueue &deliveryQueue,
			StreamStatistics &streamStatistics,
			deliverer::DeliveryClock &deliveryClock,
			const StreamReferencePoint &streamReferencePoint,
			DeliveryMode &deliveryMode,
			SyncContextFactory &flushContextFactory,
			SyncContextFactory &abandonContextFactory,
			const abr_session_config_t &sessionConfig,
			InterruptibleSleepBase& sleeper,
			bool supportMultipleStreamDownloads,
            ChunkSegmenterProvider &segmenterProvider,
            abr::porting::auto_ptr<NotifyShutDownDone> notifyShutDownDone) :
		BufferReceiver(session, systemCounter, callback, bandwidthPolicy, contentDownloader, chunkPreprocessor,
			deliveryQueue, streamStatistics, deliveryClock, streamReferencePoint, deliveryMode, flushContextFactory,
            abandonContextFactory, sessionConfig, sleeper, supportMultipleStreamDownloads, segmenterProvider),
          m_notifyShutDownDone(notifyShutDownDone){
		}

		/**
		 * @see BufferReceiver::waitUntilSegmentAvailable().
		 * As these tests are single-threaded, the wait on condition variable can be suppressed.
		 */
		virtual bool waitUntilSegmentAvailable(const DurationMs timeout, const long minSegmentAvailability, const unsigned long maxAllocatedDataSize, const unsigned long estimatedSegmentSize, bool requiresAvailableSegment, porting::mutex::scoped_lock *const relayLock) const {
			return true;
		}
        virtual void waitForShutDown() {
            // Notify the preprocessor that can resume its execution.
            (*m_notifyShutDownDone)();
            join();
        }
        abr::porting::auto_ptr<NotifyShutDownDone> m_notifyShutDownDone;
	};
    /**
     * @brief getBufferReceiver allows derived fixture to replace the BufferReceiver.
     * @return the  bufferReceiver to be used by the fixture
     */
    virtual abr::porting::auto_ptr<abr::BufferReceiver> getBufferReceiver() {
        struct notifyShutDownDoneImpl : public NotifyShutDownDone {
             notifyShutDownDoneImpl(ContentDownloaderType& testDownloaderType) :
                 m_testDownloaderType(testDownloaderType) {}
             virtual void operator()() {
                m_testDownloaderType.shutdownCalled();
            }
            ContentDownloaderType& m_testDownloaderType;
        };

        return abr::porting::auto_ptr<abr::BufferReceiver>(new BufferReceiverNoWait(
            0,
            replaceStubSystemCounter(),
            replaceStubCallbacks(),
            *m_bandwidthPolicy,
            *m_contentDownloader,
            *m_chunkPreprocessor,
            m_deliveryQueue,
            m_streamStatistics,
            *m_deliveryClock,
            m_streamReferencePoint,
            m_deliveryMode,
            m_flushContextFactory,
            m_abandonContextFactory,
            m_sessionConfig,
            m_sleeper,
            m_supportMultipleStreams,
            *this,
            abr::porting::auto_ptr<NotifyShutDownDone>(new notifyShutDownDoneImpl(*m_testDownloaderType))));
    }


protected:
    abr::porting::auto_ptr<NotAllocatableWrapper<abr::SystemCounter> > m_systemCounter;
    abr::test::BufferReceiverCallbackHandler m_callbacks;
    abr::porting::auto_ptr<ChunkPreprocessorType> m_chunkPreprocessor;
    abr::StreamReferencePoint m_streamReferencePoint;
    abr::DeliveryMode m_deliveryMode;
    abr::SyncContextFactory m_flushContextFactory;
    abr::SyncContextFactory m_abandonContextFactory;
    ABR_SESSION_CONFIG m_sessionConfig;
    abr::StreamStatistics m_streamStatistics;
    abr::stubs::DeliveryQueueStub m_deliveryQueue;
    abr::porting::auto_ptr<abr::deliverer::paced::Segmenter> m_segmenter;
    abr::porting::auto_ptr<ContentDownloaderType> m_testDownloaderType;
    abr::porting::auto_ptr<NotAllocatableWrapper<abr::deliverer::DeliveryClock> > m_deliveryClock;
    abr::porting::auto_ptr<abr::BufferReceiver> m_bufferReceiver;
    abr::porting::auto_ptr<abr::stubs::BandwidthPolicySnooper> m_bandwidthPolicy;
    abr::porting::auto_ptr<abr::ContentDownloader> m_contentDownloader;
    ObservableSleeper m_sleeper;
    Primitive<bool, true> m_supportMultipleStreams;
};

/**
 * Basic fixture that only uses stubs
 */
typedef BufferReceiverBasicFixture<abr::stubs::ChunkPreprocessorStub, abr::stubs::ContentDownloaderStub> BufferReceiverTest;

class BufferReceiverNetworkErrorTest : public BufferReceiverBasicFixture<abr::mocks::TrivialPreprocessor, abr::mocks::DownloadFromExpectations> {
public:
    struct RetryCallbacks : public abr::test::BufferReceiverCallbackHandler {
        RETRIEVAL_ERROR_ACTION &m_action;
        RetryCallbacks(RETRIEVAL_ERROR_ACTION& action) : m_action(action) {}
        virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus) { return m_action; }
        virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus) { return m_action; }
    };

    BufferReceiverNetworkErrorTest() : m_retryAction(ABR_DONT_RETRY), m_retryCallbacksHandler(m_retryAction) {}

    virtual abr::BaseSystemCounter &replaceStubSystemCounter() {
        return *m_testDownloaderType;
    }
    abr::test::BufferReceiverCallbackHandler &replaceStubCallbacks() {
        return m_retryCallbacksHandler;
    }
    // Some tests want the retrieval to be retried, but we don't want this to be used for most tests
    // At end of test we want the action to be ABR_DONT_RETRY so that we don't get extra MISSING chunks
    // or download attempts if the BufferReveiver download thread is not shut down as quickly
    void setRetryAction(RETRIEVAL_ERROR_ACTION action) { m_retryAction = action; }
protected:
    RETRIEVAL_ERROR_ACTION m_retryAction;
    RetryCallbacks m_retryCallbacksHandler;
};

// helper to alter network error test RETRIEVAL_ERROR_ACTION during test
struct SetRetryAction : abr::mocks::Checker {
    SetRetryAction(abr::network_tests::BufferReceiverNetworkErrorTest *test, RETRIEVAL_ERROR_ACTION action) :
        m_test(test), m_action(action){
    }

    void check() {
        m_test->setRetryAction(m_action);
    }
    Checker* clone() const {
        return new SetRetryAction(m_test, m_action);
    }

    abr::network_tests::BufferReceiverNetworkErrorTest *m_test;
    RETRIEVAL_ERROR_ACTION m_action;
};

class BufferReceiverNetworkInteractionTest : public BufferReceiverBasicFixture<abr::mocks::TrivialPreprocessor, abr::mocks::DownloadFromExpectations> {
public:


    struct ObservableCallbacks : public ObservableEndOfAssetCallbackHandler,
                                 public ObservableReviewBufferExpiringCallbackHandler,
                                 public ObservableStatisticsCallbackHandler {
    };

    abr::BaseSystemCounter &replaceStubSystemCounter() {
        return *m_testDownloaderType;
    }
    abr::test::BufferReceiverCallbackHandler &replaceStubCallbacks() {
        return m_observableCallbacksHandler;
    }

    bool sleep(const unsigned long timeoutMs) {
        m_testDownloaderType->sleep(timeoutMs);
        return true;
    }
    ObservableSleeper& getSleeper() {
        return m_sleeper;
    }

protected:
    ObservableCallbacks m_observableCallbacksHandler;
};

class BufferReceiverQuerySourceUriNoPSITest : public BufferReceiverNetworkInteractionTest {
public:
    virtual void initialiseConfiguration(ABR_SESSION_CONFIG &config) {
        // ensure ABR_METADATA_PARSE_PSI is not set
        // this is the default anyway, but being explicit
        config._metadataParsingControl = 0;
    }

};

class BufferReceiverNetworkInteractionRetryDownloadsTest : public BufferReceiverBasicFixture<abr::mocks::TrivialPreprocessor, abr::mocks::DownloadFromExpectations> {
public:


    struct ObservableCallbacksWithRetry : public ObservableEndOfAssetCallbackHandler,
                                 public ObservableReviewBufferExpiringCallbackHandler
    {
        virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus) {
            return ABR_RETRY;
        }
    };

    abr::BaseSystemCounter &replaceStubSystemCounter() {
        return *m_testDownloaderType;
    }
    abr::test::BufferReceiverCallbackHandler &replaceStubCallbacks() {
        return m_observableCallbacksHandler;
    }

protected:
    ObservableCallbacksWithRetry m_observableCallbacksHandler;

};




class BufferReceiverInternalStateTest : public BufferReceiverBasicFixture<abr::mocks::TrivialPreprocessor, abr::mocks::DownloadFromExpectations> {
public:

    unsigned long getAcquiredByteCount();

    virtual abr::BaseSystemCounter &replaceStubSystemCounter() {
        return *m_testDownloaderType;
    }
};

class BufferReceiverPandaNetworkInteractionTest : public BufferReceiverBasicFixture<abr::mocks::TrivialPreprocessor, abr::mocks::DownloadFromExpectations> {
public:
    virtual void initialiseConfiguration(ABR_SESSION_CONFIG &config) {
        config._panda._flags = ABR_SESSION_CONFIG::PANDA::ENABLED;
        config._panda._probeBandwidth = 700000;
        config._panda._probeConvergenceRate = static_cast<unsigned long>(0.07 * 100);
        config._panda._bufferConvergenceRate = static_cast<unsigned long>(0.2 * 100);
        config._panda._upshiftSafetyMargin = static_cast<unsigned long>(0.1 * 100);
        config._panda._smoothingConvergenceRate = static_cast<unsigned long>(0.1 * 100);
        config._panda._targetBufferLevel = 10000;
    }

    virtual abr::BaseSystemCounter &replaceStubSystemCounter() {
        return *m_testDownloaderType;
    }
};


#ifdef ABR_BYTE_RANGE_SUPPORTED
class BufferReceiverNetworkInteractionByteRangeTest : public BufferReceiverBasicFixture<abr::mocks::TrivialPreprocessor, abr::mocks::DownloadFromExpectations> {

};

#endif


}
}


#endif
