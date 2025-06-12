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
#ifndef LISTPOPULATIONPROXY_H
#define LISTPOPULATIONPROXY_H

#include "AbrCommon.h"
#include "Primitive.h"

namespace legacy_abr {

/// Forward declaration of owning class.
template<typename T>
class ListPopulationProxy;

/**
 * Proxy class for managing notifications of a lists modificiations.
 * T refers to the list type.
 */
template<typename T>
class ListObjectProxy {
public:
    /**
     * Create a proxy with a list owner.
     * @param listOwner The owning list.
     */
    explicit ListObjectProxy(ListPopulationProxy<T> &listOwner);

    /**
     * Move ownership to a list proxy.
     * @param other Move ownership from this proxy.
     */
    ListObjectProxy(const ListObjectProxy<T> &other);

    /**
     * Destroy the proxy and commit changes.
     */
    ~ListObjectProxy();

    /**
     * Dereference the list.
     * @return Modifiable list.
     */
    T *operator->();

    /**
     * Dereference the list.
     * @return Modifiable list.
     */
    T &operator*();
private:
    /// Reference to the owning list.
    ListPopulationProxy<T> &m_listOwner;
    /// Flag to indicate if we ownership has moved.
    mutable Primitive<bool> m_diffused;
};

/**
 * Proxy for a list which adds status callbacks.
 * T is the underlying list type.
 */
template<typename T>
class ListPopulationProxy : private porting::noncopyable {
    friend class ListObjectProxy<T>;
public:
    /**
     * Construct a new list proxy.
     * @param callback The callback interface to use for status callbacks.
     */
    explicit ListPopulationProxy(ConsumerStatusCallback &callback);

    /**
     * Provide write access to the list.
     * @return List proxy object.
     */
    ListObjectProxy<T> operator*();

    /**
     * Provide read-only access to the list.
     * @return List pointer.
     */
    const T *operator->() const;

    /**
     * Provide read-only access to the list.
     * @return List reference.
     */
    operator const T &() const;

    /**
     * Commit any pending state changes, notify the client.
     */
    void commitState();

    /**
     * Clear the underlying list contents (via flush) but do not trigger empty buffer
     * notification.
     */
    void clear();

private:
    enum State {
         /// The list is empty.
         STATE_EMPTY,
         /// The list is populated.
         STATE_POPULATED
    };

    /**
     * Close the list modification, notify the consumer of state changes.
     */
    void scopeClose();

    /// The consumer callback object to notify.
    ConsumerStatusCallback &m_callback;
    /// The most recently acknowledged state.
    Primitive<State> m_state;
    /// A flag to indicate if current state change notification has been postponed.
    Primitive<bool> m_stateAwaitingCommit;
    /// The list and its contents that we are proxying.
    T m_list;
};

} // namespace abr

#include "ListPopulationProxyInline.h"

#endif

