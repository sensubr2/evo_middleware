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
#include "DeliveryClock.h"

namespace legacy_abr { 
namespace deliverer {

DeliveryClock::DeliveryClock(legacy_abr::BaseSystemCounter &systemCounter)
: m_lastSystemTime(systemCounter.get())
, m_deliveryTime()
, m_lastTickTime(m_lastSystemTime)
, m_systemCounter(systemCounter) {
}

void DeliveryClock::initialiseDeliveryTime(const legacy_iso13818_1::PCR &deliveryTime, const legacy_iso13818_1::PCR &burstSizeInPcr) {
    m_lastSystemTime = m_systemCounter.get();
    m_lastTickTime = m_lastSystemTime;
    m_deliveryTime = deliveryTime;
    m_burstSizeInPcr = burstSizeInPcr;
}

void DeliveryClock::updateBurstSizeInPcr(const legacy_iso13818_1::PCR &burstSizeInPcr) {
    m_burstSizeInPcr = burstSizeInPcr;
}

const legacy_iso13818_1::PCR DeliveryClock::getBurstSizeInPcr() const {
    return m_burstSizeInPcr.isValid() ? m_burstSizeInPcr : legacy_iso13818_1::PCR(0);
}

bool DeliveryClock::updateDeliveryTime() {
    const AbsoluteTimeValue now = m_systemCounter.get();
    if(m_deliveryTime.isValid()) {
        m_deliveryTime = getDeliveryTimeAt(now);
    }
    m_lastSystemTime = now;
    const bool hasTicked = (m_lastSystemTime - m_lastTickTime) > 1000;
    if(hasTicked) {
        m_lastTickTime = m_lastSystemTime;
    }
    return hasTicked;
}

legacy_iso13818_1::PCR DeliveryClock::getDeliveryTimeAt(const AbsoluteTimeValue currentTime) const {
    legacy_iso13818_1::PCR deliveryTime = m_deliveryTime;
    if(deliveryTime.isValid()) {
        legacy_iso13818_1::PCR elapsed;
        const long msElapsed = currentTime - m_lastSystemTime;
        elapsed.fromMilliseconds(msElapsed * m_deliveryRate / trick_mode::TRICK_MODE_SINGLE_SPEED_MULTIPLIER);
        deliveryTime += elapsed;
    }
    return deliveryTime;
}

void DeliveryClock::invalidateDeliveryTime() {
    m_deliveryTime.invalidate();
}

DurationMs DeliveryClock::calculateDeliveryTimeDelta(const legacy_iso13818_1::PCR &time) const {
    // If there is a modulus being discarded in our delivery time calculation add 1ms
    const DurationMs msDelta = 
      m_deliveryTime.isValid() &&
      // Check for a delta between the delivery clock in milliseconds and pcr, by 
      // converting back and forth and checking for any truncation.
      ((time > m_deliveryTime) && static_cast<DurationMs>((legacy_iso13818_1::PCR().fromMilliseconds((time - m_deliveryTime).toMilliseconds()) < time - m_deliveryTime))) ?
      // If there is truncation, add an additional 1ms delta for the modulus, else 0ms.
      1L : 0L;
    return m_deliveryTime.isValid() ? (time - m_deliveryTime).toMilliseconds() * m_deliveryRate / trick_mode::TRICK_MODE_SINGLE_SPEED_MULTIPLIER + msDelta : 0;
}

const legacy_iso13818_1::PCR &DeliveryClock::getDeliveryTime() const {
    return m_deliveryTime;
}

void DeliveryClock::setDeliveryRate(const int deliveryRate, const legacy_iso13818_1::PCR &clockAdjustment) {
    m_deliveryRate = deliveryRate;
    if(clockAdjustment.isValid()) {
        m_lastSystemTime = m_systemCounter.get();
        m_deliveryTime += clockAdjustment;
    }
}

int DeliveryClock::getDeliveryRate() const {
    return m_deliveryRate;
}

bool DeliveryClock::isValid() const {
    return m_deliveryTime.isValid();
}

} // namespace deliverer
} // namespace legacy_abr
