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
#include "DeliveryMode.h"

#include "DeliveryModeChangeListener.h"

namespace abr {

void DeliveryMode::addListener(DeliveryModeChangeListener &listener) {
    porting::mutex::scoped_lock lock(m_listenersMutex);
    m_listeners.push_back(&listener);
}

void DeliveryMode::removeListener(DeliveryModeChangeListener &listener) {
    porting::mutex::scoped_lock lock(m_listenersMutex);
    m_listeners.remove(&listener);
}

DeliveryMode::SET_DELIVERY_MODE_RESULT DeliveryMode::setDeliveryMode(const ABR_DELIVERY_MODE &newDeliveryMode, const bool synchronous) {
    SET_DELIVERY_MODE_RESULT result = SET_DELIVERY_MODE_CHANGE_ACCEPTED;

    if (m_deliveryMode != newDeliveryMode) {
        porting::mutex::scoped_lock lock(m_listenersMutex);
        LOG_LOW("Delivery mode change request from " + toString(m_deliveryMode) + " to " + toString(newDeliveryMode));
        ListenersContainerType::iterator currListener = m_listeners.begin();

        const ABR_DELIVERY_MODE oldMode = m_deliveryMode;
        m_deliveryMode = newDeliveryMode;

        while (currListener != m_listeners.end() && result == SET_DELIVERY_MODE_CHANGE_ACCEPTED) {

            if ((*currListener)->handleDeliveryModeChanged(oldMode, newDeliveryMode)) {
                ++currListener;
            } else {
                result = SET_DELIVERY_MODE_CHANGE_REJECTED;
            }
        }

        if (result == SET_DELIVERY_MODE_CHANGE_REJECTED) {
            LOG_WARNING("Delivery mode change was rejected.  Rolling back to old delivery mode.");
            // Rollback delivery mode change.
            m_deliveryMode = oldMode;

            // Notify all the listeners we have told about the change that it the delivery mode has changed back.
            for (ListenersContainerType::iterator rollbackListener = m_listeners.begin(); rollbackListener != currListener; ++rollbackListener) {
                if (!(*rollbackListener)->handleDeliveryModeChanged(newDeliveryMode, m_deliveryMode)) {
                    LOG_LOW("Rolling back the delivery mode was rejected by a delivery mode change handler.  Delivery mode will be rolled back anyway!");
                }
            }
        } else {
            if (synchronous) {
                LOG_LOW("Waiting for delivery mode change to complete.");
                for (ListenersContainerType::iterator changeListener = m_listeners.begin(); changeListener != m_listeners.end(); ++changeListener) {
                    (*changeListener)->waitForDeliveryModeChangeCompletion();
                }
            }
            LOG_LOW("Delivery mode has successfully been updated.");
        }
    } else {
        LOG_LOW("Simplified handling of delivery mode change to " + toString(newDeliveryMode) + " because this is the current delivery mode.");
        porting::mutex::scoped_lock lock(m_listenersMutex);
        for (ListenersContainerType::iterator changeListener = m_listeners.begin(); changeListener != m_listeners.end(); ++changeListener) {
            (*changeListener)->notifyDeliveryModeUnchanged(newDeliveryMode);
        }
        if (synchronous) {
            LOG_LOW("Waiting for delivery mode signalling to complete.");
            for (ListenersContainerType::iterator changeListener = m_listeners.begin(); changeListener != m_listeners.end(); ++changeListener) {
                (*changeListener)->waitForDeliveryModeChangeCompletion();
            }
        }
        LOG_LOW("Delivery mode unchanged, notifications sent.");
        result = SET_DELIVERY_MODE_UNMODIFIED;
    }

    return result;
}

DeliveryMode::operator ABR_DELIVERY_MODE() const {
    return m_deliveryMode;
}

porting::string DeliveryMode::toString(const ABR_DELIVERY_MODE &deliveryMode) {
    porting::string value;
#ifdef ABR_ENABLE_LOGGING
    switch (deliveryMode) {
        case ABR_DELIVERY_MODE_NOT_DELIVERING:
            value = "DISCARDING";
            break;
        case ABR_DELIVERY_MODE_PAUSED:
            value = "PAUSED";
            break;
        case ABR_DELIVERY_MODE_DELIVERING:
            value = "RUNNING";
            break;
        case ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC:
            value = "RESYNC";
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
#endif
    return value;
}

} // namespace abr // LCOV_EXCL_LINE

