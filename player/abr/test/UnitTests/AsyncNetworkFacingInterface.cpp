/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "AsyncNetworkFacingInterface.h"

namespace abr {
    namespace test {

        porting::mutex AsyncNetworkFacingMutex;
        IAsyncTestSingleton* AsyncTestSingletonPtr = NULL;

        void SetAsyncTestSingleton(IAsyncTestSingleton* test) {
            porting::mutex::scoped_lock lock(AsyncNetworkFacingMutex);
            AsyncTestSingletonPtr = test;
        }
        IAsyncTestSingleton* GetAsyncTestSingleton() {
            porting::mutex::scoped_lock lock(AsyncNetworkFacingMutex);
            return AsyncTestSingletonPtr;
        }

        void AsyncCallbackBridge::queueEvent(const porting::shared_ptr< ::abr::Event >& event) {
            m_executor.addEvent(porting::shared_ptr<AsyncEvent>(new AsyncEvent(event, getCurrentTime())));
        }
        porting::shared_ptr<CancellableWorkFunctor> AsyncCallbackBridge::queueDelayedEvent(DurationMs delay, const porting::shared_ptr< ::abr::Event >& event) {
            porting::shared_ptr<AsyncEvent> delayedEvent(new AsyncEvent(event, getCurrentTime() + delay));
            m_executor.addEvent(delayedEvent);
            return delayedEvent;
        }
        porting::shared_ptr<CancellableWorkFunctor> AsyncCallbackBridge::queueTimedEvent(AbsoluteTimeValue absoluteTime, const porting::shared_ptr< ::abr::Event >& event) {
            porting::shared_ptr<AsyncEvent> timedEvent(new AsyncEvent(event, absoluteTime));
            m_executor.addEvent(timedEvent);
            return timedEvent;
        }

        void AsyncCallbackBridge::beginDocumentTransfer(MemoryPoolType pool, const UriPair& source, const Uri& parent,
            IDocumentRequesterProgressNotificator* requesterProgressNotificator)
        {
            porting::shared_ptr<abr::EStartDocumentTransfer> event(new abr::EStartDocumentTransfer(pool, source, parent, requesterProgressNotificator));
            queueEvent(event);
        }

        void AsyncCallbackBridge::reloadPlaylist(MemoryPoolType pool, const UriPair& source, const Uri& parent,
            IDocumentRequesterProgressNotificator* requesterProgressNotificator)
        {
            porting::shared_ptr<abr::EReloadPlaylist> event(new abr::EReloadPlaylist(pool, source, parent, requesterProgressNotificator));
            queueEvent(event);
        }

        porting::shared_ptr<CancellableWorkFunctor> AsyncCallbackBridge::delayReloadPlaylist(MemoryPoolType pool, AbsoluteTimeValue reloadTime,
            const UriPair& source, const Uri& parent, IDocumentRequesterProgressNotificator* requesterProgressNotificator)
        {
            porting::shared_ptr<abr::EReloadPlaylist> event(new abr::EReloadPlaylist(pool, source, parent, requesterProgressNotificator));
            return queueTimedEvent(reloadTime, event);
        }

        void AsyncCallbackBridge::beginFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo,
            porting::string referenceId)
        {
            porting::shared_ptr<abr::EStartFragmentTransfer> event(new abr::EStartFragmentTransfer(pool, requesterProgressNotificator));
            event->parentUrl = parent;
            event->requestUrl = source;
            event->preprocess.clone(preprocessInfo);

            queueEvent(event);
        }

        porting::shared_ptr<CancellableWorkFunctor> AsyncCallbackBridge::deferredFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
            IFragmentRequesterProgressNotificator* requesterProgressNotificator,
            const PreprocessInfo& preprocessInfo, const DurationMs delayBeforeTransfer,
            porting::string referenceId)
        {
            porting::shared_ptr<abr::EStartFragmentTransfer> event(new abr::EStartFragmentTransfer(pool, requesterProgressNotificator));
            event->parentUrl = parent;
            event->requestUrl = source;
            event->preprocess.clone(preprocessInfo);

            return queueDelayedEvent(delayBeforeTransfer, event);
        }

        void AsyncCallbackBridge::goToIdleState(bool seekable, bool usePendingSeek) {
            SyncContext flushContext;
            porting::shared_ptr<abr::ExGracefulStop> event = abr::ExGracefulStop::makeStopRequest(m_callbacks,
                false, // flush deliverer
                !seekable,  // end up in idle state instead of seekable idle state
                flushContext, // ask deliverer to notify host
                usePendingSeek);
            queueEvent(event);
        }

    } // namespace test
} // namespace abr
