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
#ifndef DELIVERYDRIVENFEEDBACK_H
#define DELIVERYDRIVENFEEDBACK_H

#include "AbrCommon.h"
#include "Primitive.h"

namespace legacy_abr {
namespace deliverer {

/**
 * Groups all feedback statistics driven from the deliverer.
 * This struct is a subset of ABR_FEEDBACK_DETAIL.
 */
struct DeliveryDrivenFeedback : private legacy_abr::NotAllocatable {
    /// Value to be populated in ABR_FEEDBACK_DETAIL::_downloadedChunkNo.
    Primitive<unsigned long> m_downloadedChunkNo;
    /// Value to be populated in ABR_FEEDBACK_DETAIL::_downloadedChunkSize.
    Primitive<unsigned long> m_downloadedChunkSize;
    /// Value to be populated in ABR_FEEDBACK_DETAIL::_downloadedChunkObservedBitrate.
    Primitive<BitsPerSecond> m_downloadedChunkObservedBitrate;
    /// Value to be populated in ABR_FEEDBACK_DETAIL::_decoderChunkNo.
    Primitive<unsigned long> m_decoderChunkNo;
    /// Value to be populated in ABR_FEEDBACK_DETAIL::_decoderChunkSize.
    Primitive<unsigned long> m_decoderChunkSize;
    /// Value to be populated in ABR_FEEDBACK_DETAIL::_decoderChunkBitrate.
    Primitive<BitsPerSecond> m_decoderChunkBitrate;
    /// Value to be populated in ABR_FEEDBACK_DETAIL::_decoderChunkObservedBitrate.
    Primitive<BitsPerSecond> m_decoderChunkObservedBitrate;       
};

} // namespace deliverer
} // namespace legacy_abr

#endif
