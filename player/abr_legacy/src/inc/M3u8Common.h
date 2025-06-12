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
#ifndef M3U8COMMON_H
#define M3U8COMMON_H

namespace legacy_abr {

namespace m3u8 {

/**
 * A class to hold data and functionality common to all main M3u8 elements
 */
class M3u8Common {

public:

    /**
     * Used to convert the bit rate
     * @return The bit rate multiplier
     */
    static unsigned int getBitrateMultiplier();

private:
    /**
     * destructor
     */
    ~M3u8Common() {}

    /// The multiplier used to convert bit rate values in the pointer file to bits-per-second
    static const unsigned int m_bitrateMultiplier;
};

} // namespace m3u8

} // namespace abr

#endif // #ifndef M3U8COMMON_H
