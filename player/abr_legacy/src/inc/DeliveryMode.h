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
#ifndef DELIVERYMODE_H
#define DELIVERYMODE_H

#include "AbrCommon.h"

#include "Primitive.h"

namespace legacy_abr {

struct DeliveryModeChangeListener;

/**
 * A class to encapsulate the current delivery mode.
 */
class DeliveryMode : private porting::noncopyable, private NotAllocatable {
public:
    /**
     * Add a listener to be notified of delivery mode notifications.
     * @param listener The listener to add.
     */
    void addListener(DeliveryModeChangeListener &listener);

    /**
     * Remove a listener from the list of registered delivery mode listeners.
     * If the listener is not registered, the request is ignored.
     * @param listener The listener to remove.
     */
    void removeListener(DeliveryModeChangeListener &listener);

    /** The possible return values of a set delivery mode call. */
    enum SET_DELIVERY_MODE_RESULT {
        /** The delivery mode change was rejected. */
        SET_DELIVERY_MODE_CHANGE_REJECTED,
        /** The delivery mode change was accepted. */
        SET_DELIVERY_MODE_CHANGE_ACCEPTED,
        /** The requed delivery mode is the same as the current delivery mode. */
        SET_DELIVERY_MODE_UNMODIFIED
    };

    /**
     * Change the current delivery mode for this session.
     * @param newDeliveryMode The new delivery mode to use.
     * @param synchronous A flag indicating that this function should wait for the change to complete before returning 
     * @return True if the delivery mode change wasn't rejected by a listener and rolled back.
     */
    SET_DELIVERY_MODE_RESULT setDeliveryMode(const DEPRECATED_ABR_DELIVERY_MODE &newDeliveryMode, const bool synchronous);

    /**
     * A conversion operator enable use of built in comparison operators.
     * @return The current delivery mode enum value.
     */
    operator DEPRECATED_ABR_DELIVERY_MODE() const;

    /**
     * Convert the delivery mode to a string for logging.
     * @param deliveryMode The delivery mode.
     * @return A string representation of the delivery mode value.
     */
    static porting::string toString(const DEPRECATED_ABR_DELIVERY_MODE &deliveryMode);

private:
    /// The container type to use for holding the listeners registered.
    typedef porting::list<DeliveryModeChangeListener *> ListenersContainerType;

    /// A list of currently registered listeners.
    ListenersContainerType m_listeners;

    /// A mutex for access to listeners.
    porting::mutex m_listenersMutex;
    
    /// The current delivery mode.
    Primitive<DEPRECATED_ABR_DELIVERY_MODE, DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING> m_deliveryMode;
};

} // namespace legacy_abr

#endif
