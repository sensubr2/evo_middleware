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
#ifndef DELIVERYMODECHANGELISTENER_H
#define DELIVERYMODECHANGELISTENER_H

#include "DeliveryMode.h"

namespace abr {

/**
 * A change listener notification interface for delivery mode changes.
 */
struct DeliveryModeChangeListener {
    /**
     * Virtual destructor.  Stop gcc compiler complaining.
     */
    virtual ~DeliveryModeChangeListener() {}

    /**
     * Notified when the sessions delivery mode has been changed by the user.
     * A handler can reject the delivery mode change by returning false.
     * @param oldDeliveryMode The previous delivery mode.
     * @param newDeliveryMode The new delivery mode.
     * @return True if the delivery mode change was allowed by the delivery mode.
     */
    virtual bool handleDeliveryModeChanged(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) = 0;

    /**
     * Notified when the sessions delivery mode has not been changed by the user,
     * because the old and new modes were the same, just requires change completion
     * callback to be raised and the change completion waiter to be signalled.
     * @param deliveryMode The delivery mode.
     */
    virtual void notifyDeliveryModeUnchanged(const ABR_DELIVERY_MODE deliveryMode) = 0;

    /**
     * Blocks the caller until the delivery mode change has been put into 
     * effect by the change listener.
     * If the listener does nothing to apply the delivery mode change, the
     * call will return immediately.
     */
    virtual void waitForDeliveryModeChangeCompletion() = 0;
};

}

#endif
