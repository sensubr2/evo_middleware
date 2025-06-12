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
#ifndef TRICKMODEFILTERDISPATCHERINLINE_H
#define TRICKMODEFILTERDISPATCHERINLINE_H

#include "TrickModeFilterDispatcher.h"

#include "PMT.h"
#include "TsPacketHeaderTypes.h"

namespace legacy_abr {

namespace trick_mode {
#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT

template<bool configureDownstreamFilters, typename FilterData, typename AudioFilter, typename VideoFilter, typename PcrFilter>
TrickModeFilterDispatcher<configureDownstreamFilters, FilterData, AudioFilter, VideoFilter, PcrFilter>::TrickModeFilterDispatcher() {
}

template<bool configureDownstreamFilters, typename FilterData, typename AudioFilter, typename VideoFilter, typename PcrFilter>
TrickModeFilterDispatcher<configureDownstreamFilters, FilterData, AudioFilter, VideoFilter, PcrFilter>::TrickModeFilterDispatcher(const TrickModeConfiguration &trickModeConfiguration) : TrickModeFilter(trickModeConfiguration) {
}

static bool inPidList(const porting::uint16_t pid, const porting::vector<porting::uint16_t> &pidList) {
    bool found = false;

    porting::vector<porting::uint16_t>::const_iterator
      pidListEnd = pidList.end();

    for (porting::vector<porting::uint16_t>::const_iterator i = pidList.begin(); !found && i != pidListEnd; ++i) {
        found = pid == *i;
    }

    return found;
}

template<bool configureDownstreamFilters, typename FilterData, typename AudioFilter, typename VideoFilter, typename PcrFilter>
int TrickModeFilterDispatcher<configureDownstreamFilters, FilterData, AudioFilter, VideoFilter, PcrFilter>::getPidTypeFlags(const porting::uint16_t pid) const {
    int pidFlags = PID_TYPE_UNKNOWN;

    if (pid == 0) {
        pidFlags = PID_TYPE_PAT;
    } else if (pid == m_pmtPid) {
        pidFlags = PID_TYPE_PMT;
    } else if (inPidList(pid, m_audioPids)) {
        pidFlags = PID_TYPE_AUDIO;
    } else if (inPidList(pid, m_videoPids)) {
        pidFlags = PID_TYPE_VIDEO;
    } else {
        // other cases ignored: klocwork requires at least a comment in the final else in an if-else-if chain
    }

    if (m_pcrPid && pid == m_pcrPid) {
        pidFlags |= PID_TYPE_PCR;
    }

    return pidFlags;
}

template<bool configureDownstreamFilters, typename FilterData, typename AudioFilter, typename VideoFilter, typename PcrFilter>
void TrickModeFilterDispatcher<configureDownstreamFilters, FilterData, AudioFilter, VideoFilter, PcrFilter>::processStream(const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &buffer, legacy_abr::porting::vector<IndexData::Index> &irm) {
    ContiguousBuffer cb(buffer);

    const unsigned long bufferSize = cb.getSize();

    int packetCount = 0;

    AudioFilter audioFilter;
    VideoFilter videoFilter;
    PcrFilter pcrFilter;

    for (size_t count = 0; count < bufferSize; count += legacy_iso13818_1::TS_PACKET_SIZE) {

        using namespace legacy_iso13818_1;
        using namespace legacy_iso13818_1::ts_packet;

        ContiguousBuffer cb2 = cb + count;
        bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, ts_packet::Type, bitstream::EmptyDecodingProfile>
            tsPacket(bitstream::make_buffer(cb2, legacy_iso13818_1::TS_PACKET_SIZE));

        const porting::uint16_t pid = tsPacket.get<PID>();

        // TODO: For now, assume the PMT is the second packet in the file.
        if (packetCount == 1) {
            m_pmtPid = pid;
        }

        const int pidTypeFlags = getPidTypeFlags(pid);

        switch (pidTypeFlags & PID_TYPE_NO_PCR_FILTER) {
            case PID_TYPE_PAT:
                // TODO: Parse PAT to retrieve service list.
                break;
            case PID_TYPE_PMT:
                parsePmt(reinterpret_cast<unsigned char *>(&cb[count]));
                break;
            case PID_TYPE_AUDIO:
                audioFilter(getConfiguration().m_trickModeSpeedDirection, packetCount, m_filterData, tsPacket, irm);
                break;
            case PID_TYPE_VIDEO:
                videoFilter(getConfiguration().m_trickModeSpeedDirection, packetCount, m_filterData, tsPacket, irm);
                break;
            default:
                // default case required for MISRA compliance - if this is an error it needs to be handled as such
                break;
        }

        if (pidTypeFlags & PID_TYPE_PCR) {
            pcrFilter(getConfiguration().m_trickModeSpeedDirection, packetCount, m_filterData, tsPacket, irm);
        }

        ++packetCount;
    }
}

template<bool configureDownstreamFilters, typename FilterData, typename AudioFilter, typename VideoFilter, typename PcrFilter>
void TrickModeFilterDispatcher<configureDownstreamFilters, FilterData, AudioFilter, VideoFilter, PcrFilter>::parsePmt(unsigned char *const data) {
    legacy_abr::porting::vector<DEPRECATED_ABR_STREAM_DETAIL> streamCollection;
    legacy_iso13818_1::PMT(data).parsePmt(streamCollection);

    for (legacy_abr::porting::vector<DEPRECATED_ABR_STREAM_DETAIL>::const_iterator i = streamCollection.begin(); i != streamCollection.end(); ++i) {
        switch (i->_type) {
            case DEPRECATED_ABR_STREAM_AUDIO:
                m_audioPids.push_back(i->_id);
                LOG_MILESTONE("Discovered audio PID " + porting::lexical_cast<porting::string>(i->_id) + ".");
                break;
            case DEPRECATED_ABR_STREAM_VIDEO:

                LOG_MILESTONE("Discovered video PID " + porting::lexical_cast<porting::string>(i->_id) + ".  Assuming this is the PCR pid.");
                m_videoPids.push_back(i->_id);
                // Rubbish, but assume the video pid is also the PCR pid for now.
                m_pcrPid = i->_id;
                break;
            case DEPRECATED_ABR_STREAM_SUBTITLE:
                // Log the discovery but do nothing
                LOG_MILESTONE("Discovered subtitle PID " + porting::lexical_cast<porting::string>(i->_id) + ".");
                break;
            default:
                LOG_ERROR("Unexpected stream type " + porting::lexical_cast<porting::string>(i->_type) + ".");
                break;
                
        }
    }
}

#endif

} // namespace trick_mode

} // namespace abr

#endif

