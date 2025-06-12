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
#ifndef IFRAMETRICKMODEFILTER_H
#define IFRAMETRICKMODEFILTER_H

#include "Primitive.h"
#include "SmoothTrickModeFilter.h"

namespace legacy_abr {

namespace trick_mode {

#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT

#ifdef ABR_CANNED_IFRAME_TRICKMODES

struct IFrameTrickModeFilterData : SmoothTrickModeFilterData {
    legacy_iso13818_1::PCR m_firstPcr;
    Primitive<int> m_continuityCounter;
};

struct FilterIFrames : RestampPtsDts {
    void operator()(const int speed, const size_t packetCount, IFrameTrickModeFilterData &filterData, bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> &tsPacket, legacy_abr::porting::vector<IndexData::Index> &irm);
private:
    enum IndicesParseStatus {
        INDICES_NOT_EXAMINED,
        INDICES_BEING_PARSED,
        INDICES_PARSED
    };
    
    Primitive<IndicesParseStatus, INDICES_NOT_EXAMINED> m_indexParsedStatus;

    enum AfterIFrameAction {
        ACTION_NOT_AFTER_IFRAME,
        ACTION_WAIT_FOR_PUSI,
        ACTION_INSERT_END_OF_SEQUENCE,
        ACTION_BLANK
    };
    
    Primitive<AfterIFrameAction, ACTION_NOT_AFTER_IFRAME> m_afterIFrameAction;

    legacy_abr::porting::vector<IndexData::Index>::const_iterator m_idxIter;
    Primitive<size_t> m_idxCount;
    legacy_abr::porting::vector<IndexData::Index>::const_iterator m_iframeStartIter;
    Primitive<size_t> m_iframeStartOfs;
};

typedef
    TrickModeFilterDispatcher<
        false /* Don't configure downstream filters. */,
        IFrameTrickModeFilterData,
        NullPid /* audio */,
        FilterIFrames /* video */,
        RestampPcr /* pcr */> IFrameTrickModeFilter;

#else

typedef
    TrickModeFilterDispatcher<
        true /* Allow configuration of downstream filters. */,
        NoData,
        NoOp /* audio */,
        NoOp /* video */,
        NoOp /* pcr */> IFrameTrickModeFilter;
        
#endif
#endif

} // namespace trick_mode

} // namespace abr

#endif
