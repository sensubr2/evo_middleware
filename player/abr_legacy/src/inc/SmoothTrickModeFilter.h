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
#ifndef SMOOTHTRICKMODEFILTER_H
#define SMOOTHTRICKMODEFILTER_H

#include "PCR.h"
#include "Primitive.h"
#include "TrickModeFilterDispatcher.h"
#include "TsPacketHeaderTypes.h"

namespace legacy_abr {

namespace trick_mode {

#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT
struct NoData {};

/**
 * Data associated with a smooth trick mode operation.
 */
struct SmoothTrickModeFilterData : NoData {
    /// The first pcr in a smooth trick mode operation.
    legacy_iso13818_1::PCR m_firstPcr;
};

/**
 * An operation that makes no modification.  This can be optimised out by the compiler.
 */
struct NoOp {
    void operator()(const int, const size_t, NoData &, bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> &, legacy_abr::porting::vector<IndexData::Index> &) {}
};

/**
 * An operation that nulls out a pid.
 */
struct NullPid {
    /**
     * Null out a pid.
     * @param speed Trick mode speed.
     * @param packetCount The number of packets through the stream.
     * @param filterData Data for this filter (no data required).
     * @param tsPacket The packet to modify.
     * @param irm The index reading manager data containing stream information.
     */
    void operator()(const int speed, const size_t packetCount, NoData &filterData, bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> &tsPacket, legacy_abr::porting::vector<IndexData::Index> &irm);
};

/**
 * Restamp a PCR value to play back the content at a different rate.
 */
struct RestampPcr {
    /**
     * Restamp PCR values to playback the content at a different rate.
     * @param speed The playback speed.
     * @param packetCount The number of packets through the stream.
     * @param filterData Data required for trick mode modifications.
     * @param tsPacket The packet to modify.
     * @param irm The index reading manager data containing stream information.
     */
    void operator()(const int speed, const size_t packetCount, SmoothTrickModeFilterData &filterData, bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> &tsPacket, legacy_abr::porting::vector<IndexData::Index> &irm);
};

/**
 * Restamp presentation and decode timestamps to modify presentation rate.
 */
struct RestampPtsDts {
    /**
     * Restamp presentation and decode timestamps to modify presentation rate.
     * @param speed The playback speed.
     * @param packetCount The number of packets through the stream.
     * @param filterData Data required for trick mode modifications.
     * @param tsPacket The packet to modify.
     * @param irm The index reading manager data containing stream information.
     */
    void operator()(const int speed, const size_t packetCount, SmoothTrickModeFilterData &filterData, bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> &tsPacket, legacy_abr::porting::vector<IndexData::Index> &irm);
private:
    /**
     * Modify a PTS or DTS value.
     * @param filterData Data required for trick mode modifications.
     * @param speed The playback speed.
     * @param f32_30 Representative bits from the PTS/DTS value.
     * @param f29_15 Representative bits from the PTS/DTS value.
     * @param f14_0 Representative bits from the PTS/DTS value.
     * @param w32_30 Representative bits to set in the PTS/DTS value.
     * @param w29_15 Representative bits to set in the PTS/DTS value.
     * @param w14_0 Representative bits to set in the PTS/DTS value.
     */
    template<typename T32_30, typename T29_15, typename T14_0, typename W32_30, typename W29_15, typename W14_0>
    void restampPtsDtsValue(const SmoothTrickModeFilterData &filterData, const int speed, const T32_30 &f32_30, const T29_15 &f29_15, const T14_0 &f14_0, W32_30 w32_30, W29_15 w29_15, W14_0 w14_0);
};

/// The filter type to apply for smooth trick modes.
typedef
    TrickModeFilterDispatcher<
        false /* Don't configure downstream filters */,
        SmoothTrickModeFilterData,
        NullPid /* audio */,
        RestampPtsDts /* video */,
        RestampPcr /* pcr */> SmoothTrickModeFilter;
#endif
} // namespace trick_mode

} // namespace abr

#endif
