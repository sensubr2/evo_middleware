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
#ifndef ACCESSLOCKEDRESOURCE_H
#define ACCESSLOCKEDRESOURCE_H

#include "AbrCommon.h"

#include "Primitive.h"

namespace legacy_abr {

/**
 * Provides shared read and exclusive write access to a resource.
 * @param T The resource type.
 */
template<typename T>
class AccessLockedResource : 
    private NotAllocatable,
    private porting::noncopyable {
    /** Allow shared read access to this resource. */
    friend class ReadAccess;

    /** Allow exclusive write access to this resource. */
    friend class WriteAccess;
public:
    /** Typedef for the resource type. */
    typedef T ResourceType;

    /** A class for read access for this locked resource. */
    class ReadAccess;
    /** A class for write access for this locked resource. */
    class WriteAccess;
private:
    /// The resource to lock.
    T m_resource;
    /// The number of active read locks.
    mutable Primitive<int> m_readLocks;
    /// The number of active write locks.
    Primitive<int> m_writeLocks;
    /// A mutex for the read and write locks.
    mutable porting::mutex m_lockMutex;
    /// A condition to indicate a read or write lock has been freed.
    mutable porting::condition m_lockFreedCondition;
};

/**
 * Provides shared read access to a resource.
 */
template<typename T>
class AccessLockedResource<T>::ReadAccess : 
    public NotAllocatable,
    private porting::noncopyable {
public:
    /**
     * Construct a new access lock for reading resource t, incrementing the lock count.
     * Construction will block until all write locks have been freed.
     * @param t The resource to lock for read access.
     */
    ReadAccess(const AccessLockedResource<T> &t);

    /**
     * Decreases the read lock count for this resource, decrementing the lock count.
     * Notifies other waiting locks that this read lock has been freed.
     */
    ~ReadAccess();

    /**
     * Const conversion operator.
     * @return read-locked instance.
     */
    operator const T&() const;

private:
    /// The access locked resource.
    const AccessLockedResource<T> &m_accessLock;
};

/**
 * Provides exclusive write access to a resource.
 */
template<typename T>
class AccessLockedResource<T>::WriteAccess : 
    public NotAllocatable,
    private porting::noncopyable {
public:
    /**
     * Construct a new access lock for reading resource t, incrementing the write lock count.
     * Construction will block until all read and write locks have been freed.
     * @param t The resource to lock for write access.
     */
    WriteAccess(AccessLockedResource<T> &t);

    /**
     * Decreases the read lock count for this resource, decrementing the write lock count.
     * Notifies other wiating locks that this write lock has been freed.
     */
    ~WriteAccess();


    /**
     * Conversion operator.
     * @return write-locked instance.
     */
    operator T&();

private:
    /// The access locked resource.
    AccessLockedResource<T> &m_accessLock;
};

} // namespace legacy_abr

#include "AccessLockedResourceInline.h"

#endif
