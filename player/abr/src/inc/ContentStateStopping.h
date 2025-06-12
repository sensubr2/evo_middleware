/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTSTATESTOPPING_H
#define CONTENTSTATESTOPPING_H

#include "ContentStateBase.h"

namespace abr {

    /// Transitional state for state machine, heading to Idle/SeekableIdle/ShutdownState

    class StoppingState : public AbortingStates {
        porting::shared_ptr<ExGracefulStop> m_stopEvent;

        StoppingState(StoppingState& shuttingDownState);
    public:

        StoppingState(porting::shared_ptr<StateContext>& ctx, porting::shared_ptr<ExGracefulStop> event);

        ContentState* cloneState() { return new StoppingState(*this); }

        EventResult handleAllTransfersComplete(EventResult& originalResult);

        virtual const porting::string getName() const {
            if(!m_stopEvent) {
                return "Stopping with no event!";
            } else if(m_stopEvent->stopIsFinal) {
                return "Stopping->Shutdown";
            } else if(m_stopEvent->requireChannelChangeToResume) {
                return "Stopping->Idle";
            } else {
                return "Stopping->SeekableIdle";
            }
        }

        virtual EventResult visit(ExGracefulStop& event) {
            if (m_stopEvent) {
                m_stopEvent->finaliseEvent();
                // If the old stop event wanted a flush we will notify here
                // that it has completed so as to not block any synchronous
                // stop that is waiting on it.
                if (m_stopEvent->flushDelivererBuffer) {
                    if (event.flushDelivererBuffer) {
                        // if the buffer is going to be flushed by the stop that replaces
                        // this one we will just notify the sync context of the current
                        // event now
                        m_stopEvent->notifySyncContext();
                    } else {
                        // If the current stop wants a flush but the next does not we
                        // will move the flush context to the next stop
                        event.flushDelivererBuffer = true;
                        event.flushContext = m_stopEvent->flushContext;
                    }
                }
            }

            porting::string currentEventName(getName());
            m_stopEvent = event.move();
            porting::string newEventName(getName());
            LOG_LOW("Changing stop event from " + currentEventName + " to " + newEventName);

            EventResult result;
            checkCompletion(result);
            return result;
        }
        virtual EventResult visit(EProtocolSelectionComplete& event) { return ignoreAndCheckCompletion(event); }
        virtual EventResult visit(ETuneComplete& event) { return ignoreAndCheckCompletion(event); }
        virtual EventResult visit(ExLicenseAcquired& event) { return ignoreAndCheckCompletion(event); }
        virtual EventResult visit(EPositionComplete& event) { return ignoreAndCheckCompletion(event); }
        virtual EventResult visit(EEndOfStream& event) { return ignoreAndCheckCompletion(event); }

        virtual EventResult visit(EDocumentTransferFailed& event) {
            return handleAndCheckCompletion(event);
        }

        virtual EventResult visit(ETimeoutCheck& event) {
            return handleAndCheckCompletion(event);
        }
        virtual EventResult visit(ECancelSingleTransfer& event) {
            return handleAndCheckCompletion(event);
        }
        virtual EventResult visit(EDocumentTransferComplete& event) {
            return handleAndCheckCompletion(event);
        }
        // virtual EventResult visit(EDocumentTransferFailed& event);
        virtual EventResult visit(EFragmentPieceReceived& event) { return handle(event); }
        virtual EventResult visit(EFragmentTransferComplete& event) {
            return handleAndCheckCompletion(event);
        }
        virtual EventResult visit(EFragmentTransferFailed& event) {
            return handleAndCheckCompletion(event);
        }
        virtual EventResult visit(EPreprocessComplete& event) { return handle(event); }
        virtual EventResult visit(ENetworkOffPeriod &event) { return ignoreAndCheckCompletion(event); }
        virtual EventResult visit(ECheckCancelCompletion& event);
        virtual EventResult visit(EDispatchFrame& event) { return ignore(event); }
        virtual EventResult visit(ExDeliveryModeChange& event) { return handle(event); }
        virtual EventResult visit(EResetRedirection& event) { return handle(event); }
        virtual EventResult visit(ExQueryIframeDetails& event) { return handleAndReportError(event); }
    };


} // namespace abr

#endif // CONTENTSTATESTOPPING_H
