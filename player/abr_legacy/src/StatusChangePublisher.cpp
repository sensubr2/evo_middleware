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
#include "AbrCommon.h"

#include "StatusChangePublisher.h"

namespace legacy_abr {

StatusChangePublisher::StatusChangePublisher() : 
	m_lastStatus(DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) {
}

void StatusChangePublisher::notifyStatus(const DEPRECATED_ABR_STATUS newStatus, ConsumerStatusCallback &notifier) {
    // Filter repeat notifications.
    if (newStatus != m_lastStatus) {
        m_lastStatus = newStatus;
        notifier.handleStatusNotification(newStatus);
    }
}

void StatusChangePublisher::reset() {
	m_lastStatus = DEPRECATED_ABR_STATUS_NOT_A_PROBLEM;
}

} // namespace legacy_abr
