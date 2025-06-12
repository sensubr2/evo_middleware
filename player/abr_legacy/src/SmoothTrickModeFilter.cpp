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
#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT
#include "SmoothTrickModeFilter.h"

#include "BitstreamBuffer.h"
#include "BitstreamRandomAccessor.h"
#include "BitstreamRead.h"
#include "BitstreamTypes.h"
#include "ContiguousBuffer.h"
#include "PesHeaderTypes.h"
#include "PCR.h"
#include "PMT.h"
#include "TsPacketHeaderTypes.h"
#include "TSPacket.h"

namespace legacy_abr {

namespace trick_mode {

void NullPid::operator()(const int speed, const size_t packetCount, NoData &filterData, bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> &tsPacket, legacy_abr::porting::vector<IndexData::Index> &irm) {

    enum {
        NULL_PID = 0x1fff
    };

    tsPacket.get<legacy_iso13818_1::ts_packet::PID>() = NULL_PID;
    tsPacket.get<legacy_iso13818_1::ts_packet::ADAPTATION_FIELD_CONTROL>() = legacy_iso13818_1::TSPacket::AF_PayloadOnly;
}

template<typename T32_30, typename T29_15, typename T14_0, typename W32_30, typename W29_15, typename W14_0>
void RestampPtsDts::restampPtsDtsValue(const SmoothTrickModeFilterData &filterData, const int speed, const T32_30 &f32_30, const T29_15 &f29_15, const T14_0 &f14_0, W32_30 w32_30, W29_15 w29_15, W14_0 w14_0) {
    bitstream::LocalStorage<bitstream::Uimsbf<3> >::LocalStorageType bits32_30 = f32_30;
    bitstream::LocalStorage<bitstream::Uimsbf<15> >::LocalStorageType bits29_15 = f29_15; 
    bitstream::LocalStorage<bitstream::Uimsbf<15> >::LocalStorageType bits14_0 = f14_0;
    enum {
        BIT_OFFSET_32_30 = 30,
        BIT_OFFSET_29_15 = 15
    };

    bitstream::LocalStorage<bitstream::Uimsbf<3> > pcr32_30(bits32_30);
    bitstream::LocalStorage<bitstream::Uimsbf<15> > pcr29_15(bits29_15);
    bitstream::LocalStorage<bitstream::Uimsbf<15> > pcr14_0(bits14_0);

    pcr32_30.postRead(pcr32_30.m_value);
    pcr29_15.postRead(pcr29_15.m_value);
    pcr14_0.postRead(pcr14_0.m_value);

    enum { bitmask15Bits = 0x7fff };

    legacy_iso13818_1::PCR thisPcr((pcr32_30.m_value << BIT_OFFSET_32_30) | (pcr29_15.m_value << BIT_OFFSET_29_15) | pcr14_0.m_value, 0);

    if (filterData.m_firstPcr.isValid()) {
        // Update the PCR with a multiplication of the delta since the first PCR.

        // Could go negative! :(
        const legacy_iso13818_1::PCR pcrDelta((thisPcr - filterData.m_firstPcr).getValue() * 1000 / speed);
        const legacy_iso13818_1::PCR::PCR_BASE_TYPE pcrBase = filterData.m_firstPcr.getBase() + pcrDelta.getBase();

        pcr32_30.m_value = static_cast<porting::uint8_t>(pcrBase >> BIT_OFFSET_32_30);
        pcr29_15.m_value = (pcrBase >> BIT_OFFSET_29_15) & bitmask15Bits;
        pcr14_0.m_value = pcrBase & bitmask15Bits;

        pcr32_30.preCommit(pcr32_30.m_value);
        pcr29_15.preCommit(pcr29_15.m_value);
        pcr14_0.preCommit(pcr14_0.m_value);

        w32_30 = pcr32_30.m_value;
        w29_15 = pcr29_15.m_value;
        w14_0 = pcr14_0.m_value;
    }

}

void RestampPtsDts::operator()(const int speed, const size_t packetCount, SmoothTrickModeFilterData &filterData, bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> &tsPacket, legacy_abr::porting::vector<IndexData::Index> &indexes) {

    using namespace legacy_iso13818_1;
    using namespace legacy_iso13818_1::ts_packet;
    
    enum {
        AF_PAYLOAD_BITMASK = 0x1,
        AF_ADAPTATION_FIELD_BITMASK = 0x2
    };

    // Is the PUSI bit set?
    if (tsPacket.get<PAYLOAD_UNIT_START_INDICATOR>() == 1) {
        porting::uint8_t afControl = tsPacket.get<ADAPTATION_FIELD_CONTROL>();

        // Does the packet have a payload.
        if (afControl & AF_PAYLOAD_BITMASK) {
            int payloadBitOffset = 
                tsPacket.get<ADAPTATION_FIELD>().getOffsetBits();

            if (tsPacket.get<ADAPTATION_FIELD_CONTROL>() & AF_ADAPTATION_FIELD_BITMASK) {
                // Add the length field size, plus the adaptation field length in bits.
                payloadBitOffset += 
                    bitstream::detail::DataTypeOf<adaptation_field::Type, adaptation_field::ADAPTATION_FIELD_LENGTH>::Type::EncapsulatedType::SIZE_BITS +
                    tsPacket.get<ADAPTATION_FIELD>()->get<adaptation_field::ADAPTATION_FIELD_LENGTH>() * BITS_IN_BYTE;
            }

            bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, pes::Type, bitstream::EmptyDecodingProfile>
                pesHeader(bitstream::BitstreamBuffer<char *>(tsPacket.getBuffer().getData() + payloadBitOffset / BITS_IN_BYTE, legacy_iso13818_1::TS_PACKET_SIZE - payloadBitOffset / BITS_IN_BYTE));

            const char packetStartCodePrefix[3] = { 0x00, 0x00, 0x01 };
            enum { STREAM_ID_VIDEO = 0xe0 };
            if (bitstream::Read<pes::Type, pes::PACKET_START_CODE_PREFIX>(pesHeader) == packetStartCodePrefix) {
                if (bitstream::Read<pes::Type, pes::STREAM_ID>(pesHeader) == STREAM_ID_VIDEO) {
                    
                    porting::uint8_t ptsDtsFlags =
                        bitstream::Read<pes::stream_id_group_1::Type, pes::stream_id_group_1::PTS_DTS_FLAGS>(
                            *pesHeader.get<pes::STREAM_ID_GROUP_1>()
                        );

                    enum { PTS_DTS_FLAGS_PTS_ONLY = 0x2, PTS_DTS_FLAGS_BOTH = 0x3 };

                    using namespace pes::stream_id_group_1;
                    switch (ptsDtsFlags) {
                        case PTS_DTS_FLAGS_PTS_ONLY:
                            restampPtsDtsValue(
                                filterData,
                                speed,
                                bitstream::Read<pts_dts_10::Type, pts_dts_10::PTS_32_30>(*pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_10>()),
                                bitstream::Read<pts_dts_10::Type, pts_dts_10::PTS_29_15>(*pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_10>()),
                                bitstream::Read<pts_dts_10::Type, pts_dts_10::PTS_14_0>(*pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_10>()),
                                pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_10>()->get<pts_dts_10::PTS_32_30>(),
                                pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_10>()->get<pts_dts_10::PTS_29_15>(),
                                pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_10>()->get<pts_dts_10::PTS_14_0>());
                            break;
                        case PTS_DTS_FLAGS_BOTH:
                            restampPtsDtsValue(
                                filterData,
                                speed,
                                bitstream::Read<pts_dts_11::Type, pts_dts_11::PTS_32_30>(*pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()),
                                bitstream::Read<pts_dts_11::Type, pts_dts_11::PTS_29_15>(*pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()),
                                bitstream::Read<pts_dts_11::Type, pts_dts_11::PTS_14_0>(*pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()),
                                pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()->get<pts_dts_11::PTS_32_30>(),
                                pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()->get<pts_dts_11::PTS_29_15>(),
                                pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()->get<pts_dts_11::PTS_14_0>());
                            restampPtsDtsValue(
                                filterData,
                                speed,
                                bitstream::Read<pts_dts_11::Type, pts_dts_11::DTS_32_30>(*pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()),
                                bitstream::Read<pts_dts_11::Type, pts_dts_11::DTS_29_15>(*pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()),
                                bitstream::Read<pts_dts_11::Type, pts_dts_11::DTS_14_0>(*pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()),
                                pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()->get<pts_dts_11::DTS_32_30>(),
                                pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()->get<pts_dts_11::DTS_29_15>(),
                                pesHeader.get<pes::STREAM_ID_GROUP_1>()->get<PTS_DTS_11>()->get<pts_dts_11::DTS_14_0>());
                            break;
                        default:
                            // default case required for MISRA compliance - if this is an error it needs to be handled as such
                            break;
                    }
                }
            }
        }
    }
}

void RestampPcr::operator()(const int speed, const size_t packetCount, SmoothTrickModeFilterData &filterData, bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> &tsPacket, legacy_abr::porting::vector<IndexData::Index> &irm) {
    using namespace legacy_iso13818_1;
    using namespace legacy_iso13818_1::ts_packet;

    enum {
        AF_PAYLOAD_BITMASK = 0x1,
        AF_ADAPTATION_FIELD_BITMASK = 0x2
    };

    // Is the adaptation field present?
    if (tsPacket.get<ts_packet::ADAPTATION_FIELD_CONTROL>() & AF_ADAPTATION_FIELD_BITMASK) {
        // Is the adaptation field length > 0?
        if (tsPacket.get<ts_packet::ADAPTATION_FIELD>()->get<adaptation_field::ADAPTATION_FIELD_LENGTH>() != 0) {
            using namespace legacy_iso13818_1::ts_packet::adaptation_field;
            // Is the PCR flag set?
            if (tsPacket.get<ts_packet::ADAPTATION_FIELD>()->get<adaptation_field::ADAPTATION_FIELD_PAYLOAD>()->get<payload::PCR_FLAG>()) {
                using namespace legacy_iso13818_1::ts_packet::adaptation_field::payload;
                // Retrieve the current PCR from the packet.
                const legacy_iso13818_1::PCR thisPcr =
                    legacy_iso13818_1::PCR(
                        tsPacket.get<ts_packet::ADAPTATION_FIELD>()
                            ->get<adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                            ->get<payload::PCR>()
                            ->get<pcr::PROGRAM_CLOCK_REFERENCE_BASE>(),
                        tsPacket.get<ts_packet::ADAPTATION_FIELD>()
                            ->get<adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                            ->get<payload::PCR>()
                            ->get<pcr::PROGRAM_CLOCK_REFERENCE_EXTENSION>());
                if (!filterData.m_firstPcr.isValid()) {
                    // Record the current PCR as the first PCR seen.
                    filterData.m_firstPcr = thisPcr;
                } else {
                    // Update the PCR with a multiplication of the delta since the first PCR.
                    const legacy_iso13818_1::PCR updatedPcr(legacy_iso13818_1::PCR((thisPcr - filterData.m_firstPcr).getValue() * 1000 / speed) + filterData.m_firstPcr);
                    const legacy_iso13818_1::PCR::PCR_BASE_TYPE pcrBase = updatedPcr.getBase();
                    tsPacket.get<ts_packet::ADAPTATION_FIELD>()
                        ->get<adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                        ->get<payload::PCR>()
                        ->get<pcr::PROGRAM_CLOCK_REFERENCE_BASE>() = pcrBase;
                    tsPacket.get<ts_packet::ADAPTATION_FIELD>()
                        ->get<adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                        ->get<payload::PCR>()
                        ->get<pcr::PROGRAM_CLOCK_REFERENCE_EXTENSION>() = updatedPcr.getExt(pcrBase);
                }
            }
        }
    }
}

} // namespace trick_mode

} // namespace legacy_abr

#endif
