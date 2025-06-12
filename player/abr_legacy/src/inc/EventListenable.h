/*
 * Copyright (c) 2012: NDS Limited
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
#ifndef EVENTLISTENABLE_H
#define EVENTLISTENABLE_H

#include "PortableObjects.h"

namespace legacy_abr {

/**
 * A simple template base class to encapsulate event listener registration and
 * event notifications.
 * @param ListenableType The class type of the event that can be listened to.
 */
template<typename ListenableType>
class EventListenable  {
public:
    /**
     * Public method to add a listener for this event.
     * @param listener The listener to add.
     */
    void addListener(ListenableType &listener);

    /**
     * Public method to remove a listener for this event.
     * @param listener The listener to remove.
     */
    void removeListener(ListenableType &listener);

protected:
    /** The container type used to store registered listeners. */
    typedef porting::set<ListenableType*> ListenableContainerType;

    /**
     * A protected default constructor to prevent direct instantiation.
     */
    EventListenable() {}

    /**
     * Destructor.
     */
    ~EventListenable() {}

    /**
     * Returns a const reference to the set of registered listeners.
     * @return A reference to the set of registered listeners.
     */
    const ListenableContainerType &getListeners() const;

    /**
     * Notify all registered listeners that the listened event has occurred.
     * @param mfp A pointer to the member function to call.
     * @param value The value to provide to the listeners.
     */
    template<typename MemFunPtr>
    void fireEvent(MemFunPtr mfp) const;

    /**
     * Notify all registered listeners that the listened event has occurred.
     * @param mfp A pointer to the member function to call.
     * @param value The value to provide to the listeners.
     */
    template<typename MemFunPtr, typename ValueType>
    void fireEvent(MemFunPtr mfp, ValueType value) const;

    /**
     * Notify all registered listeners that the listened event has occurred.
     * @param mfp A pointer to the member function to call.
     * @param value1 The first parameter value to provide to the listeners.
     * @param value2 The second parameter value to provide to the listeners.
     */
    template<typename MemFunPtr, typename ValueType1, typename ValueType2>
    void fireEvent(MemFunPtr mfp, ValueType1 value1, ValueType2 value2) const;

    /**
     * Notify all registered listeners that the listened event has occurred.
     * @param mfp A pointer to the member function to call.
     * @param value1 The first parameter value to provide to the listeners.
     * @param value2 The second parameter value to provide to the listeners.
     * @param value3 The third parameter value to provide to the listeners.
     */
    template<typename MemFunPtr, typename ValueType1, typename ValueType2, typename ValueType3>
    void fireEvent(MemFunPtr mfp,  ValueType1 value1, ValueType2 value2, ValueType3 value3) const;

    /**
     * Notify all registered listeners that the listened event has occurred.
     * @param mfp A pointer to the member function to call.
     * @param value1 The first parameter value to provide to the listeners.
     * @param value2 The second parameter value to provide to the listeners.
     * @param value3 The third parameter value to provide to the listeners.
     * @param value4 The fourth parameter value to provide to the listeners.
     */
    template<typename MemFunPtr, typename ValueType1, typename ValueType2, typename ValueType3, typename ValueType4>
    void fireEvent(MemFunPtr mfp,  ValueType1 value1,  ValueType2 value2, ValueType3 value3, ValueType4 value4) const;

    /**
     * Notify all registered listeners that the listened event has occurred.
     * @param mfp A pointer to the member function to call.
     * @param value1 The first parameter value to provide to the listeners.
     * @param value2 The second parameter value to provide to the listeners.
     * @param value3 The third parameter value to provide to the listeners.
     * @param value4 The fourth parameter value to provide to the listeners.
     * @param value5 The fifth parameter value to provide to the listeners.
     */
    template<typename MemFunPtr, typename ValueType1, typename ValueType2, typename ValueType3, typename ValueType4, typename ValueType5>
    void fireEvent(MemFunPtr mfp, ValueType1 value1, ValueType2 value2, ValueType3 value3, ValueType4 value4, ValueType5 value5) const;
private:
    /** A container to store the registered listeners. */
    ListenableContainerType _listeners;
};
}
#include "EventListenableInline.h"

#endif

