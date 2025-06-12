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
#ifndef __ACCESS_UNIT_FIFO_H__
#define __ACCESS_UNIT_FIFO_H__

#include "AbrCommon.h"

namespace legacy_iso13818_1 {

/**
 * Used to help manage access units (e.g. video frames, audio frames) as they arrive in the transport stream.
 * Rather than specific syntax indicating the end of a particular access unit, it is typically only marked
 * by the arrival of the next unit.
 * This class helps manage the notion of the "current" unit (the one that is not yet finished) and a number
 * of completed ones (those that are finished).
 * 
 * Calling push() results in the creation of a new unit. This becomes the current unit.
 * The previous current unit is added to the completed list.
 * Whilst held within this class, memory will be managed internally.
 * Control of the memory passes to the caller during getLastAccessUnit().
 */
template <class T>
class AccessUnitFifo : public legacy_abr::Allocatable {
public:
    /**
     * Indicates whether there are any completed units or not.
     */
    bool hasCompleteAccessUnit() const {
        return !m_fifo.empty();
    }
    /**
     * Returns the oldest access unit from the completed list.
     * The caller must call hasCompleteAccessUnit() before using this function.
     * The caller is responsible for releasing the returned object.
     * @return The oldest unit.
     */
    T *getLastAccessUnit() {
        T *const pic = m_fifo.front();
        m_fifo.pop_front();
        return pic;
    }
    /**
     * Peek at the front.
     */
    T *peek() {
        return m_fifo.front();
    }
    /**
     * Push the object specified in place of the current unit.
     * This results in the previous current unit moving to the completed list.
     * @param[in] t The new current object (specify 0 to have no current unit).
     */
    void push(T *const t) {
        if(m_current.get() != 0) {
            m_fifo.push_back(m_current.release());
        }
        m_current.reset(t);
    }
    /**
     * Automatically create a new current unit.
     * @return The new current unit.
     */
    T *push() {
        push(new T);
        return m_current.get();
    }
    /**
     * Indicates if the current unit is valid or not.
     */
    bool hasCurrentAccessUnit() const {
        return m_current.get() != 0;
    }
    /**
     * @return the current unit (may be 0).
     */
    T *current() {
        return m_current.get();
    }

    /**
     * @return the auto pointer to the current unit.
     */
    legacy_abr::porting::auto_ptr<T> currentAutoPtr() {
        return m_current;
    }
    
    /**
     * @return The number of elements in the FIFO container.
     */
    unsigned int size() const {
        return m_fifo.size();
    }

    /**
     * Remove all elements from the FIFO container.
     */
    void clear() {
        m_current.reset();
        while(hasCompleteAccessUnit()) {
            delete getLastAccessUnit();
        }
    }

    T &back() {
        m_fifo.back();
    }
protected:
    /**
     * Protected destructor ensures that this cannot be destroyed directly.
     * Release all entries in the completed list.
     */
    ~AccessUnitFifo() {
        while(hasCompleteAccessUnit()) {
            delete getLastAccessUnit();
        }
    }
private:
    ///Collection used to hold the completed list
    legacy_abr::porting::list<T*> m_fifo;
    ///Object used to manage the lifetime of the current unit.
    legacy_abr::porting::auto_ptr<T> m_current;
};
} //namespace iso13818_1

#endif
