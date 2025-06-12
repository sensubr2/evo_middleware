/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTSTATECANCELLING_H
#define CONTENTSTATECANCELLING_H

#include "ContentStateBase.h"
#include "ContentStateTuning.h"
#include "SyncContext.h"

namespace abr {

    struct CancellingState : public AbortingStates {

        porting::shared_ptr<ECancelAllTransfers> m_cancelCtx;

        CancellingState(porting::shared_ptr<StateContext>& ctx, porting::shared_ptr<ECancelAllTransfers>& event);

        CancellingState(CancellingState& cancellingState);

        virtual const porting::string getName() const { 
            if(m_cancelCtx->nextState.get() == NULL) {
                return "CancellingState";
            } else {
                return porting::string("CancellingState->") + m_cancelCtx->nextState->getName();
            }
        }

        ContentState* cloneState() { return new CancellingState(*this); }

        virtual EventResult visit(EProtocolSelectionComplete& event) { return ignore(event); }
        virtual EventResult visit(ETuneComplete& event) { return ignore(event); }
        virtual EventResult visit(ExLicenseAcquired& event) { return ignore(event); }
        virtual EventResult visit(EPositionComplete& event) { return ignore(event); }
        virtual EventResult visit(EEndOfStream& event) { return ignoreAndCheckCompletion(event); }

        virtual EventResult visit(ExGracefulStop& event);

        EventResult handleAllTransfersComplete(EventResult& originalResult);

        // once protocol has stopped any in progress operations we can move on to the next state
        //virtual EventResult visit(ECancellationComplete& event);

        virtual EventResult visit(ETimeoutCheck& event) { 
            return handleAndCheckCompletion(event);
        }

        virtual EventResult visit(ECancelSingleTransfer& event) {
            return handleAndCheckCompletion(event);
        }

        virtual EventResult visit(EDocumentTransferComplete& event) { 
            return handleAndCheckCompletion(event);
        }

        virtual EventResult visit(EDocumentTransferFailed& event) { 
            return handleAndCheckCompletion(event);
        }

        virtual EventResult visit(EFragmentPieceReceived& event) { return ignore(event); }

        virtual EventResult visit(EFragmentTransferComplete& event) { 
            return handleAndCheckCompletion(event);
        }
        virtual EventResult visit(EFragmentTransferFailed& event) { 
            return handleAndCheckCompletion(event);
        }

        virtual EventResult visit(EPreprocessComplete& event) { return handle(event); }

        virtual EventResult visit(ENetworkOffPeriod &event) { return ignoreAndCheckCompletion(event); }

        virtual EventResult visit(ECheckCancelCompletion& event);

        virtual EventResult visit(EDispatchFrame& event) {return ignore(event);}

        virtual EventResult visit(ExDeliveryModeChange& event) { return handle(event); }

        virtual EventResult visit(EResetRedirection& event) { return handle(event); }

        virtual EventResult visit(ExQueryIframeDetails& event) { return handleAndReportError(event); }
    private:
        // Flag showing that we need to check cancel completion:
        // needs to be done in handleAllTransfersComplete first time after the CancellingState is created
        bool m_checkCancelCompletion;
    };

} // namespace abr

#endif // CONTENTSTATECANCELLING_H
