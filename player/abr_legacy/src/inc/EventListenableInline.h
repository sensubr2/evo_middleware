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
#ifndef EVENTLISTENABLEINLINE_H
#define EVENTLISTENABLEINLINE_H

#include "EventListenable.h"

namespace legacy_abr {

template<typename ListenableType>
void EventListenable<ListenableType>::addListener(ListenableType &listener) {
    _listeners.insert(&listener);
}

template<typename ListenableType>
void EventListenable<ListenableType>::removeListener(ListenableType &listener) {
    //_listeners.erase(&listener);
}

template<typename ListenableType>
const typename EventListenable<ListenableType>::ListenableContainerType &EventListenable<ListenableType>::getListeners() const {
    return _listeners;
}

template<typename ListenableType>
template<typename MemFunPtr>
void EventListenable<ListenableType>::fireEvent(MemFunPtr mfp) const {
    // Take a local copy of the registered listeners to operate upon, to allow the
    // callbacks to unregister listeners from this or another thread.
    ListenableContainerType listeners(_listeners);

    porting::for_each(
        listeners.begin(),
        listeners.end(),
        porting::bind(mfp, _1));
}

template<typename ListenableType>
template<typename MemFunPtr, typename ValueType>
void EventListenable<ListenableType>::fireEvent(MemFunPtr mfp, ValueType value) const {
    // Take a local copy of the registered listeners to operate upon, to allow the
    // callbacks to unregister listeners from this or another thread.
    ListenableContainerType listeners(_listeners);

    porting::for_each(
        listeners.begin(),
        listeners.end(),
        porting::bind(mfp, _1, value));

}

template<typename ListenableType>
template<typename MemFunPtr, typename ValueType1, typename ValueType2>
void EventListenable<ListenableType>::fireEvent(MemFunPtr mfp, ValueType1 value1, ValueType2 value2) const {
    // Take a local copy of the registered listeners to operate upon, to allow the
    // callbacks to unregister listeners from this or another thread.
    ListenableContainerType listeners(_listeners);

    porting::for_each(
        listeners.begin(),
        listeners.end(),
        porting::bind(mfp, _1, value1, value2));
}

template<typename ListenableType>
template<typename MemFunPtr, typename ValueType1, typename ValueType2, typename ValueType3>
void EventListenable<ListenableType>::fireEvent(MemFunPtr mfp, ValueType1 value1, ValueType2 value2, ValueType3 value3) const {
    // Take a local copy of the registered listeners to operate upon, to allow the
    // callbacks to unregister listeners from this or another thread.
    ListenableContainerType listeners(_listeners);

    porting::for_each(
        listeners.begin(),
        listeners.end(),
        porting::bind(mfp, _1, value1, value2, value3));
}

template<typename ListenableType>
template<typename MemFunPtr, typename ValueType1, typename ValueType2, typename ValueType3, typename ValueType4>
void EventListenable<ListenableType>::fireEvent(MemFunPtr mfp, ValueType1 value1, ValueType2 value2, ValueType3 value3, ValueType4 value4) const {
    // Take a local copy of the registered listeners to operate upon, to allow the
    // callbacks to unregister listeners from this or another thread.
    ListenableContainerType listeners(_listeners);

    porting::for_each(
        listeners.begin(),
        listeners.end(),
        porting::bind(mfp, _1, value1, value2, value3, value4));
}

template<typename ListenableType>
template<typename MemFunPtr, typename ValueType1, typename ValueType2, typename ValueType3, typename ValueType4, typename ValueType5>
void EventListenable<ListenableType>::fireEvent(MemFunPtr mfp, ValueType1 value1, ValueType2 value2, ValueType3 value3, ValueType4 value4, ValueType5 value5) const {
    // Take a local copy of the registered listeners to operate upon, to allow the
    // callbacks to unregister listeners from this or another thread.
    ListenableContainerType listeners(_listeners);

    porting::for_each(
        listeners.begin(),
        listeners.end(),
        porting::bind(mfp, _1, value1, value2, value3, value4, value5));
}

} // namespace abr

#endif

