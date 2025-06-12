/*
 * Copyright (c) 2014-2019: Synamedia Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Synamedia Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Synamedia Limited. Use of this material without an express
 * license from Synamedia Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef DELIVERYPOSITION_H
#define DELIVERYPOSITION_H

#include "AbrCommon.h"
#include "Primitive.h"

namespace abr {

    /**
     * Structure for reporting position of (estimated) current frame from deliverer
     */
    struct DeliveryPosition
    {
        Primitive<DurationMs> timeSinceAssetChange;
        Primitive<DurationMs> timeSinceFlush;
        Primitive<DurationMs> timeSinceStartOfChunk;
        Primitive<unsigned long, static_cast<unsigned long>(-1)> sequenceId;
        porting::string label;
        porting::string toString() {
            return "DeliveryPosition (seq=" + porting::lexical_cast<porting::string>(sequenceId)
                + ", AC=" + porting::lexical_cast<porting::string>(timeSinceAssetChange)
                + ", F=" + porting::lexical_cast<porting::string>(timeSinceFlush)
                + ", SoC=" + porting::lexical_cast<porting::string>(timeSinceStartOfChunk) + ")";
        }
    };

    /**
     * Interface to share a DeliveryPosition object between deliverer and receiver threads
     */
    class DeliveryPositionStorageInterface
    {
    public:
        virtual ~DeliveryPositionStorageInterface() {}

        /**
         * @param[in] position New position calculated in Deliverer thread
         */
        virtual void setDeliveryPosition(const DeliveryPosition& position) = 0;
        /**
         * @returns Most recent position calculated by Deliverer thread
         */
        virtual DeliveryPosition getDeliveryPosition() const = 0;
    };

    /**
     * Implementation of sharing a DeliveryPosition object between deliverer and receiver threads
     * Provides storage and thread-safety
     */
    class DeliveryPositionStorage : public DeliveryPositionStorageInterface
    {
        mutable porting::mutex m_mutex;
        DeliveryPosition m_position;
    public:
        virtual void setDeliveryPosition(const DeliveryPosition& position);
        virtual DeliveryPosition getDeliveryPosition() const;
    };

}   // namespace abr

#endif // DELIVERYPOSITION_H
