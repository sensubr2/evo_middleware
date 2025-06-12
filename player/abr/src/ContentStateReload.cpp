/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentStateContext.h"
#include "ContentActions.h"
#include "ContentStateReload.h"
#include "ContentStateShutdown.h"
#include "ContentStateSeekableIdle.h"
#include "ContentStatePositioning.h"

// next state

// states we can go back to


namespace abr {

    ReloadState::ReloadState(porting::shared_ptr<StateContext>& ctx, ContentState* previousStateToReturn)
        : BaseStateOperations(ctx) {

        m_previousStateToReturn.reset(previousStateToReturn);
    }

    ReloadState::ReloadState(ReloadState& reloadState)
        : BaseStateOperations(reloadState.m_ctx) {

        m_previousStateToReturn.reset(reloadState.m_previousStateToReturn.release());
    }

    EventResult ReloadState::visit(EDocumentTransferComplete& event) {
        TransferContext& context = m_ctx->getTransfer(event.getPool());
        if(context.m_timeoutTask.get()) {
            context.m_timeoutTask->cancel();
        }
        porting::string responseTime = context.m_activeTransfer->getResponseTime();
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders = context.m_activeTransfer->getCustomPrivateHeaders();
        porting::shared_ptr<AfterFinishTask> task = context.m_afterFinishedTask;
        context.cleanup();

        // FIXME: handle any queued query events

        m_ctx->m_responseHandler.documentTransferComplete(event.getUrlState());

        if (m_ctx->m_isReloadingMasterPlaylist)
        {
            m_ctx->m_isReloadingMasterPlaylist = false;

            m_ctx->m_protocol->reloadMasterPlaylist(event.getCompletionTime(), 
                                                    event.getUrlState().m_sourceUri, 
                                                    event.getUrlState().m_redirectedUri, 
                                                    event.getDocument(), 
                                                    responseTime);

            EventResult result;

            result.setNewState(m_previousStateToReturn.release());

            return result;
        }
        else
        {

            // Go to the previous state(Positioning or Streaming) and go to the HlsProtocol to parse
            // the new media playlist again
            return EventResult(
                    m_previousStateToReturn.release(), 
                    new ADocumentTransferComplete(event.getUrlState().m_redirectedUri,
                                                  event.getCompletionTime(),
                                                  event.getNotificator(),
                                                  task,
                                                  event.getDocument(),
                                                  responseTime,
                                                  customPrivateHeaders));
        }
    }

} // namespace abr // LCOV_EXCL_LINE
