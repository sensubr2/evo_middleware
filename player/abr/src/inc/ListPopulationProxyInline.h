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
#ifndef LISTPOPULATIONPROXYINLINE_H
#define LISTPOPULATIONPROXYINLINE_H

#include "ListPopulationProxy.h"
#include "AudioSegment.h"
#include "WebVTTSegment.h"
#include "IsSame.h"

namespace abr {

template<typename T>
ListObjectProxy<T>::ListObjectProxy(ListPopulationProxy<T> &listOwner) : m_listOwner(listOwner) {
}

template<typename T>
ListObjectProxy<T>::ListObjectProxy(const ListObjectProxy<T> &other) : m_listOwner(other.m_listOwner) {
    other.m_diffused = true;
}

template<typename T>
ListObjectProxy<T>::~ListObjectProxy() {
    if (!m_diffused) {
        m_listOwner.scopeClose();
    }
}

template<typename T>
T *ListObjectProxy<T>::operator->() {
    return &m_listOwner.m_list;
}

template<typename T>
T &ListObjectProxy<T>::operator*() {
    return m_listOwner.m_list;
}

template<typename T>
ListPopulationProxy<T>::ListPopulationProxy(ConsumerStatusCallback &callback) : m_callback(callback) {
}

template<typename T>
ListObjectProxy<T> ListPopulationProxy<T>::operator*() {
    return ListObjectProxy<T>(*this);
}

template<typename T>
const T *ListPopulationProxy<T>::operator->() const {
    return &m_list;
}

template<typename T>
ListPopulationProxy<T>::operator const T &() const {
    return m_list;
}

template<typename T>
void ListPopulationProxy<T>::commitState() {
    if (m_stateAwaitingCommit) {
        m_stateAwaitingCommit = false;
        switch (m_state.value()) {
            case STATE_EMPTY:
                m_callback.handleStatusNotification(ABR_STATUS_BUFFER_IS_EMPTY);
                break;
            case STATE_POPULATED:
                m_callback.handleStatusNotification(ABR_STATUS_BUFFER_HAS_DATA);
                break;
            default:
                // default case required for MISRA compliance - if this is an error it needs to be handled as such
                break;
        }
    }
}

template<typename T>
void ListPopulationProxy<T>::clear() {
    m_list.clear();
}

template<typename T>
void ListPopulationProxy<T>::scopeClose() {
    if (m_list.empty() ^ (m_state == STATE_EMPTY)) {
        switch (m_state.value()) {
            case STATE_EMPTY:
                // Tell the client about these state changes immediately.
                m_stateAwaitingCommit = true;
                m_state = STATE_POPULATED;
                LOG_MESSAGE("Buffer no longer empty.");
                commitState();
                break;
            case STATE_POPULATED:
                // Tell the client about these state changes after we've told 
                // them about any possible causes of the state change.
                m_stateAwaitingCommit = true;
                m_state = STATE_EMPTY;
                if (is_same<T,deliverer::unpaced::AudioSegment::LIST>::value) {
                    LOG_WARNING("Audio buffer empty, expect audio glitches");
                } else if(is_same<T,deliverer::unpaced::WebVTTSegment::LIST>::value) {
                    LOG_MESSAGE("Subtitle buffer empty");
                } else {
                    LOG_WARNING("Video Buffer empty, expect Jitter!");
                }
                
                break;
            default:
                // default case required for MISRA compliance - if this is an error it needs to be handled as such
                break;
        }
    }
}

} // namespace abr

#endif

