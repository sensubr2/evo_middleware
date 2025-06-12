/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTSTATEBASE_H
#define CONTENTSTATEBASE_H

#include "ContentState.h"
#include "ContentActions.h"

namespace abr {

    /// Helper class for common event processing for multiple states
    struct BaseStateOperations : public ContentState
    {
        BaseStateOperations(porting::shared_ptr<StateContext>& ctx);

        ContentState* cloneState() = 0;

        void failQueuedQueryPromises(const porting::string& reason);

        /// Triggers move to stopping state
        EventResult handle(ExGracefulStop& event);

        EventResult handle(ECancelAllTransfers& event);

        EventResult handle(ExSetUrl& event);

        EventResult handle(ExQueryAttainedPosition& event);
        EventResult handle(ExQueryCurrentPosition& event);
        EventResult handle(ExRefreshSubchannels& event);
        EventResult handle(ExRefreshStreams& event);

        /// Handles ETransferRedirected for all states
        EventResult handle(ETransferRedirected& event);

        EventResult handle(ETimeoutCheck& event);
        EventResult handle(ECancelSingleTransfer& event);

        EventResult handle(EStartDocumentTransfer& event);
        EventResult handle(EDocumentTransferComplete& event);
        EventResult handle(EDocumentTransferFailed& event);

        EventResult handle(EStartFragmentTransfer& event);
        /// Handles EFragmentPieceReceived and queues piece for preprocessing
        EventResult handle(EFragmentPieceReceived& event);
        /// Handles EPreprocessComplete and starts next queued piece for preprocessing
        EventResult handle(EPreprocessComplete& event);

        EventResult handle(EFragmentTransferComplete& event);
        EventResult handle(EFragmentTransferFailed& event);

        EventResult handle(EReloadPlaylist& event);
        EventResult cancelDownloadsAndReload(ContentState* previousStateToReturn, const UriRedirection& state,
                                             IDocumentRequesterProgressNotificator* notificator);

        EventResult handle(ENetworkOffPeriod& event);
        EventResult handle(EDispatchFrame& event);
        EventResult handle(ExDeliveryModeChange& event);
        EventResult handle(ExSetSeekBounds& event);

        EventResult handle(EResetRedirection& event);
        EventResult handle(ExQueryIframeDetails& event);

	/// Called if derived classes are prepared to handle an event and report error to host by callback
        EventResult handleAndReportError(ExQueryIframeDetails& event);
    };

    /**
     * Helper class for states that are stopping all transfers
     * @note Some state changes result in the StateContext protocol reference being destroyed early.
     * @note Implementing classes should store a copy of the protocol reference until the next state is selected.
     * @note The ECancelAllTransfers event has a protocol reference that can be used for this, if the event is stored.
     */
    struct AbortingStates : public BaseStateOperations {
    private:
        /// ARetryCancel will write to this shared_ptr to allow the deferred cancellation check to be cancelled
        porting::shared_ptr<CancellableWorkFunctor> m_cancellationCheck;
        /// Counter recording number of ARetryCancel actions taken, to diagnose problems with cancellation
        Primitive<int> m_cancelCounter;
    protected:
        /**
         * Constructor
         * This class must be overriden so the constructor is protected
         * @param ctx The shared StateContext for the state machine
         */
        AbortingStates(porting::shared_ptr<StateContext>& ctx);

        /**
         * Checks if all transfers have completed, then calls handleAllTransfersComplete
         * @param[in/out] result Original response to event that triggered check, will be replaced by handleAllTransfersComplete
         * @returns true if the transfers have completed
         */
        bool checkCompletion(EventResult& result);

        /**
         * @returns true if transfers in all pools are complete, false if there are any in progress
         */
        bool checkAllTransfersComplete();

        /**
         * Resets the m_cancellationCheck variable and cancels the deferred event
         */
        void cleanupCancellationCheck();

        /**
         * Called once all transfers have been completed, derived classes should switch to a new state
         * @param originalResult Original response to event that triggered check
         * @returns new response to the event
         */
        virtual EventResult handleAllTransfersComplete(EventResult& originalResult) = 0;

        /**
         * Helper function that calls handle(event) and the checks for completion
         */
        template<typename E>
        EventResult handleAndCheckCompletion(E& event) {
            EventResult result = handle(event);
            checkCompletion(result);
            return result;
        }

        /**
         * Helper function that calls ignore(event) and the checks for completion
         */
        template<typename E>
        EventResult ignoreAndCheckCompletion(E& event) {
            EventResult result = ignore(event);
            checkCompletion(result);
            return result;
        }

    public:

        ~AbortingStates();

        virtual EventResult visit(ExSeekRequest& event);

        virtual EventResult visit(ExSetSeekBounds& event) { return handle(event); }

        virtual EventResult visit(ExSetUrl& event) {
            // @TODO_TechDebt should store for subsequent state to handle?
            LOG_MESSAGE(getName() + ", ignoring set url request");
            return ignore(event);
        }
        virtual EventResult visit(ERetrySetUrl& event) {
            // @TODO_TechDebt should store for subsequent state to handle?
            LOG_MESSAGE(getName() + ", ignoring retry set url request");
            return ignore(event);
        }

        virtual EventResult visit(ExQueryAttainedPosition& event) {
            LOG_MESSAGE(getName() + ", queuing query attained position request");
            return handle(event);
        }
        virtual EventResult visit(ExQueryCurrentPosition& event) {
            LOG_MESSAGE(getName() + ", queuing query current position request");
            return handle(event);
        }

        virtual EventResult visit(ExRefreshSubchannels& event) {
            LOG_MESSAGE(getName() + ", queuing refreshing subchannels request");
            return handle(event);
        }

        virtual EventResult visit(ExRefreshStreams& event) {
            LOG_MESSAGE(getName() + ", queuing refreshing streams request");
            return handle(event);
        }

        virtual EventResult visit(EStartDocumentTransfer& event) {
            LOG_MESSAGE(getName() + ", ignoring document transfer request");
            return ignore(event);
        }

        virtual EventResult visit(EStartFragmentTransfer& event) {
            LOG_MESSAGE(getName() + ", ignoring fragment transfer request");
            return ignore(event);
        }

        virtual EventResult visit(ETransferRedirected& event) {
            TransferContext& context = m_ctx->getTransfer(event.m_pool);
            // stop the transfer instead of retrying with redirected location
            context.m_transferInProgress = false;
            context.m_timeoutTask->cancel();
            // now we can see if we have cancelled all the active transfers
            LOG_MESSAGE(getName() + ", ignoring redirect request");
            EventResult result;
            checkCompletion(result);
            return result;
        }

        virtual EventResult visit(EReloadPlaylist& event) {
            LOG_MESSAGE(getName() + ", ignoring document playlist reload request");
            return ignore(event);
        }

        virtual EventResult visit(ECancelAllTransfers& event);

    };


    /**
     * Helper class for Idle and SeekableIdle states
     */
    struct IdleStates : public BaseStateOperations {
        friend class StateOperationsTests;
    protected:
        /**
         * Constructor
         * This class must be overriden so the constructor is protected
         * @param ctx The shared StateContext for the state machine
         */
        IdleStates(porting::shared_ptr<StateContext>& ctx);

        /**
         * Triggers move to Tuning state if UrlBuilder is ready
         */
        EventResult startDownload();
    };
} // namespace abr

#endif // CONTENTSTATEBASE_H
