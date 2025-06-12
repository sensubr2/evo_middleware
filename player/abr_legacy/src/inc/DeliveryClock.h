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
#ifndef __DELIVERY_CLOCK_H__
#define __DELIVERY_CLOCK_H__

#include "PCR.h"
#include "Primitive.h"
#include "SystemCounter.h"
#include "TrickModeFilter.h"

namespace legacy_abr {


namespace deliverer {

/**
 * Provides management of a software driven clock used for pacing.
 */
class DeliveryClock  : private legacy_abr::NotAllocatable {
public:
    /**
     * Constructor.
     * @param[in] systemCounter The system counter against which the delivery clock runs.
     */
    DeliveryClock(legacy_abr::BaseSystemCounter &systemCounter);
    /**
     * Initialise the delivery time according to the value specified and the current system time (maintained internally).
     * @param[in] deliveryTime The stream time to use for initialisation (it will seed subsequent use of getDeliveryTime()).
     * @param[in] burstSizeInPcr The amount of pcr ticks that have been applied to the delivery time to account for burst.
     */
    void initialiseDeliveryTime(const legacy_iso13818_1::PCR &deliveryTime, const legacy_iso13818_1::PCR &burstSizeInPcr);

    /**
     * Update the amount of burst in PCR that has been applied to the delivery clock.
     * @param[in] burstSizeInPcr The amount of pcr ticks that have been applied to the delivery time to account for burst.
     */
    void updateBurstSizeInPcr(const legacy_iso13818_1::PCR &burstSizeInPcr);

    /**
     * Return the amount of burst in PCR ticks that have been applied to the delivery clock.
     * @return The amount of burst in PCR ticks that have been applied to the delivery clock.
     */
    const legacy_iso13818_1::PCR getBurstSizeInPcr() const;

    /**
     * Update the clock based against its internal system time.
     * The return value can be used to trigger a periodic tick.
     * @return true every time 1 more second of delivery time elapses (ongoing).
     */
    bool updateDeliveryTime();

    /**
     * Returns the delivery time clock value if it were updated at a specific system time.
     * @param currentTime The time to return the delivery clock value for.
     * @return The delivery clock value.
     */
    legacy_iso13818_1::PCR getDeliveryTimeAt(const AbsoluteTimeValue currentTime) const;

    /**
     * Indicates if the delivery time is initialised or not.
     * @return true if initialised.
     */
    bool isValid() const;

    /**
     * Invalidate the delivery time and render it unusable for pacing.
     */ 
    void invalidateDeliveryTime();

    /**
     * Calculate the gap in milliseconds between the time specified and the current delivery time.
     * The return value is only usable if delivery time is valid. The caller should call isValid()
     * prior to calling this.
     * 
     * @param[in] time  The time against which to calculate the delta.
     * @return the number of milliseconds between time and the delivery time (i.e. time - delivery time).
     */
    DurationMs calculateDeliveryTimeDelta(const legacy_iso13818_1::PCR &time) const;

    /**
     * @return The underlying delivery time instance.
     */
    const legacy_iso13818_1::PCR &getDeliveryTime() const;

    /**
     * Sets the rate of the delivery clock, where 0 is stopped, 1000 is normal
     * playback 20000 is double speed, etc.
     * @param[in] deliveryRate The multiplier to apply to the delivery clock.
     * @param[in] clockAdjustment If valid (NB. zero is valid), this will adjust the internal clock by the amount specified and update the system counter reference.
     */
    void setDeliveryRate(const int deliveryRate, const legacy_iso13818_1::PCR &clockAdjustment);

    /**
     * @return the current rate of the delivery clock
     */
    int getDeliveryRate() const;
private:
    ///The last value returned from the system counter.
    AbsoluteTimeValue m_lastSystemTime;
    ///The current delivery time
    legacy_iso13818_1::PCR m_deliveryTime;
    ///Number of pcr ticks the delivery time has been adjusted by to provide first burst.
    legacy_iso13818_1::PCR m_burstSizeInPcr;
    ///The last tick
    AbsoluteTimeValue m_lastTickTime;
    ///The rate at which to advance the clock.
    Primitive<int, trick_mode::TRICK_MODE_SINGLE_SPEED_MULTIPLIER> m_deliveryRate;
    ///System counter 
    legacy_abr::BaseSystemCounter &m_systemCounter;
};

} //namespace deliverer

} //namespace legacy_abr

#endif
