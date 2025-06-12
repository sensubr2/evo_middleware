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
#include "DeliveryPosition.h"

namespace abr {

    void DeliveryPositionStorage::setDeliveryPosition(const DeliveryPosition& position) {
        porting::mutex::scoped_lock lock(m_mutex);
        m_position = position;
    }
    DeliveryPosition DeliveryPositionStorage::getDeliveryPosition() const {
        porting::mutex::scoped_lock lock(m_mutex);
        return m_position;
    }
} // namespace abr // LCOV_EXCL_LINE
