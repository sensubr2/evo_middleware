/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef TRANSFER_CONTEXT_H
#define TRANSFER_CONTEXT_H

#include "TransferHandler.h"
#include "ContentEvents.h"
#include "TimedWorkQueue.h"

namespace abr {
    class Protocol;

    /**
     * Task that can be triggered after a transfer finishes
     */
    class AfterFinishTask : protected CancellableWorkFunctor
    {
    protected:
        Action * m_nextAction;
    public:
        AfterFinishTask();
        ~AfterFinishTask();

        using CancellableWorkFunctor::cancel;
        using CancellableWorkFunctor::cancelled;
        using CancellableWorkFunctor::executed;

        /**
         * Use this function instead of CancellableWorkFunctor::operator()
         * Executes task and then updates EventResult with new action to perform.
         * @param er EventResult to populate with next action after executing task
         */
        void runTask(EventResult &er);
    };

    struct TransferContext {
        const MemoryPoolType m_pool;
        HttpHandleWrapper::Ptr m_handle;

        porting::shared_ptr<CancellableWorkFunctor> m_timeoutTask;
        porting::shared_ptr<TransferHandler> m_activeTransfer;
        Primitive<bool, false> m_transferInProgress;

        Primitive<bool, false> m_doNotStartTransfer;
        porting::shared_ptr<AfterFinishTask> m_afterFinishedTask;
            
        // list of pieces awaiting preprocessing, for this pool
        porting::list<PreprocessContext> m_pendingPreprocessCalls;
        Primitive<bool, false> m_preprocesingInProgress; // good enough to check if list is empty?

        /// @TODO need PreprocessInfoUpdateFunctor, or hardcode cutting extra data and storing new preprocess info?

        porting::shared_ptr<Event> m_pendingTransferComplete;
        porting::shared_ptr<Event> m_pendingTransferFailed;

        // want to copy the reference PTS from the first preprocessing callback result into the second preprocessing callback
        // store it here to copy to the next callback
        Pts90KHzValue m_lastPtsFromPreprocess;
        // store subtitle mapping pts from preprocessing
        Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_lastSubtitleMappingPtsFromPreprocess;
        // Describe padding area of the entire transferred data. m_paddingInfo must be reset when a new transfer starts.
        Padding m_paddingInfo;
        // Preprocess context may need to be stored if the data is too small to be sent for decryption on its own
        PreprocessContext m_preprocessContext;

        /* {
            // Start transfer, stored handler here and queues delayed event with cancel operation also stored here
            // piece arrives, add to pending preprocessing queue (some way to skip for subtitles?)
            // if no preprocessing in progress (for this pool) start one
            // preprocess complete arrives (routed here via stream id)
            // if more pending calls start new preprocess, unless pending transfer failed
            // if pending transfer failed then skip further preprocessing and report failure
            // if no more pending calls and pending transfer complete then report transfer complete
            // transfer complete arrives, if preprocessed data queued then store as pending otherwise notify
            // transfer failed arrives, if preprocessed data queued then store as pending otherwise notify
        }*/

        TransferContext(MemoryPoolType type) : m_pool(type), m_preprocessContext(type)
        {}

        TransferContext(const TransferContext& other)
            : m_pool(other.m_pool)
            , m_handle(other.m_handle)
            , m_timeoutTask(other.m_timeoutTask)
            , m_activeTransfer(other.m_activeTransfer)
            , m_transferInProgress(other.m_transferInProgress)
            , m_doNotStartTransfer(other.m_doNotStartTransfer)
            , m_afterFinishedTask(other.m_afterFinishedTask)
            , m_pendingPreprocessCalls(other.m_pendingPreprocessCalls)
            , m_preprocesingInProgress(other.m_preprocesingInProgress)
            , m_pendingTransferComplete(other.m_pendingTransferComplete)
            , m_pendingTransferFailed(other.m_pendingTransferFailed)
            , m_lastPtsFromPreprocess(other.m_lastPtsFromPreprocess)
            , m_lastSubtitleMappingPtsFromPreprocess(other.m_lastSubtitleMappingPtsFromPreprocess)
            , m_paddingInfo(other.m_paddingInfo)
            , m_preprocessContext(other.m_preprocessContext)
        {
        }

        /**
         * Resets state at the end of a transfer
         */
        void cleanup();

        /**
         * Adds a new post-event action to start the asynchronous preprocess callback with the next pending data
         * @param protcol The protocol object we wish to add to the preprocess context we will create
         * @param er EventResult to add action to
         */
        void startNextPreprocessCallback(porting::shared_ptr<Protocol> protocol, EventResult &er);
        
        void runAfterFinishedTask(EventResult &er);
        /**
         * Notify the active transfer of a delivery mode change.
         */
        void deliveryModeChanged(ABR_DELIVERY_MODE newDeliveryMode) const {
            if (m_activeTransfer.get() != NULL) {
                m_activeTransfer->deliveryModeChanged(newDeliveryMode);
            }
        }
    };
} //namespace abr

#endif // TRANSFER_CONTEXT_H
