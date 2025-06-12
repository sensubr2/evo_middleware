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
#ifndef TRICKMODEFILTERDISPATCHER_H
#define TRICKMODEFILTERDISPATCHER_H

#include "TrickModeConfiguration.h"
#include "TrickModeFilter.h"

namespace legacy_abr {

namespace trick_mode {

#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT

template<bool configureDownstreamFilters, typename FilterData, typename AudioFilter, typename VideoFilter, typename PcrFilter>
class TrickModeFilterDispatcher : public TrickModeFilter {
public:
    enum { CONFIGURE_DOWNSTREAM_FILTERS = static_cast<int>(configureDownstreamFilters) };

    TrickModeFilterDispatcher();

    explicit TrickModeFilterDispatcher(const TrickModeConfiguration &trickModeConfiguration);

    virtual void processStream(const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &buffer, legacy_abr::porting::vector<IndexData::Index> &irm);

private:
    enum PID_TYPE_FLAGS {
        PID_TYPE_UNKNOWN = 0,
        PID_TYPE_PAT = 1,
        PID_TYPE_PMT = 2,
        PID_TYPE_AUDIO = 3,
        PID_TYPE_VIDEO = 4,
        PID_TYPE_NO_PCR_FILTER = 0x7f,
        PID_TYPE_PCR = 0x80
    };

    int getPidTypeFlags(const porting::uint16_t pid) const;

    void parsePmt(unsigned char *const data);

    Primitive<porting::uint16_t> m_pmtPid;
    Primitive<int> m_pcrPid;
    porting::vector<porting::uint16_t> m_audioPids;
    porting::vector<porting::uint16_t> m_videoPids;

    FilterData m_filterData;
};

#endif

} // namespace trick_mode

} // namespace abr

#include "TrickModeFilterDispatcherInline.h"

#endif

