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
#include "SyncContext.h"

#include "AbrCommon.h"
#include "ConsumerCallback.h"
#include "SyncContextFactory.h"

namespace abr {

SyncContext::SyncContext() :
    m_owner(0) {
}

SyncContext::SyncContext(const SyncContext& sc):
    m_owner(sc.m_owner),
    m_contextId(sc.m_contextId),
    m_notifyHost(sc.m_notifyHost)  {

}

SyncContext::SyncContext(SyncContextFactory &owner, const unsigned long contextId) :
    m_owner(&owner),
    m_contextId(contextId) {
}

void SyncContext::waitForCompletion() {
    if (m_contextId) {
        m_owner->waitForCompletion(*this);
    } else {
        LOG_WARNING("Attempt to wait for completion of action, but sync context is null.");
    }
}

void SyncContext::notifyComplete(DelivererCallback &delivererCallback) {
    if (m_contextId) {
        m_owner->notifyComplete(*this);
    }
    
    // Notify the host app via AbrFlushComplete if required
    if (m_notifyHost) {
        delivererCallback.handleFlushCompleteNotification();
    }
}



void SyncContext::notifyComplete() {
    if (m_contextId) {
        m_owner->notifyComplete(*this);
    }
}

unsigned long SyncContext::getId() const {
   return m_contextId;
}

void SyncContext::setNotifyHost() {
    m_notifyHost = true;
}


} // namespace abr // LCOV_EXCL_LINE

