/*
 * Copyright (c) 2011: NDS Limited 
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
 * $Id: $
 */
#include "SyncContextFactory.h"

#include "SyncContext.h"

namespace abr {

SyncContext SyncContextFactory::newContext() {
    porting::mutex::scoped_lock l(m_stateMutex);
    return SyncContext(*this, ++m_lastIssuedId);
}

SyncContext SyncContextFactory::nullContext() {
    return SyncContext(*this, 0);
}

void SyncContextFactory::notifyComplete(const SyncContext &context) {
    porting::mutex::scoped_lock l(m_stateMutex);
    if (m_lastNotifiedId < context.getId()) {
        LOG_MESSAGE("Received notification of action completion for context " + porting::lexical_cast<porting::string>(context.getId()) + ", on " + m_name);
        m_lastNotifiedId = context.getId();
        m_actionCompleteCondition.notify_all();
    }
}

void SyncContextFactory::waitForCompletion(const SyncContext &context) {
    porting::mutex::scoped_lock l(m_stateMutex);

    struct predicate : public porting::ConditionPredicate::Predicate {
        SyncContextFactory& self;
        const SyncContext& m_context;
        predicate(SyncContextFactory& _self, const SyncContext& _context) : self(_self), m_context(_context) {}
        bool operator ()() {
            return self.m_lastNotifiedId >= m_context.getId();
        }
    };
    predicate p(*this, context);

    LOG_MESSAGE("Waiting for action to complete for context " + porting::lexical_cast<porting::string>(context.getId()) + ", on " + m_name);
    bool syncWaitRequired = false;
    if (m_lastNotifiedId < context.getId()) {
        syncWaitRequired = true;
        m_actionCompleteCondition.wait(l, porting::ConditionPredicate(p));
    }
    if (syncWaitRequired) { 
        LOG_MESSAGE("Notification of action completion received for context " + porting::lexical_cast<porting::string>(m_lastNotifiedId) + ", on " + m_name);
    } else {
      LOG_MESSAGE("Notification of action completion has already been received. Not waiting for context " + porting::lexical_cast<porting::string>(context.getId())+ ", on " + m_name);
    }
}

} // namespace abr // LCOV_EXCL_LINE

