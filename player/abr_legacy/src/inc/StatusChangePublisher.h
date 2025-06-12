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
#ifndef STATUSCHANGEPUBLISHER_H
#define STATUSCHANGEPUBLISHER_H

#include "ConsumerCallback.h"

namespace legacy_abr {

/**
 * Publishes notifications upon a change in status.
 * Given the status code for non-error notifications, each status notification 
 * change is sent to the provided status handler upon entering and exiting an
 * error status.  Notifications are not sent for entering and exiting the 
 * provided ok status.
 */
class StatusChangePublisher : private NotAllocatable {
public:
	/**
	 * Constructor.
	 */
	StatusChangePublisher();

	/**
	 * Notify the status publisher of the current status.
	 * @param newStatus The current status.
     * @param[in] notifier The interface through which to report a status change.
	 */
    void notifyStatus(const DEPRECATED_ABR_STATUS newStatus, ConsumerStatusCallback &notifier);

    void reset(void);
private:
	/** The last status code received. */
	DEPRECATED_ABR_STATUS m_lastStatus;
};

} // namespace abr

#endif
