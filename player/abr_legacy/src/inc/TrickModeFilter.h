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
#ifndef TRICKMODEFILTER_H
#define TRICKMODEFILTER_H

#include "AbrCommon.h"

#include "IndexReadingManager.h"
#include "TrickModeConfiguration.h"

namespace legacy_abr {

namespace trick_mode {

#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT

class TrickModeFilter {
public:
    virtual void processStream(const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &buffer, legacy_abr::porting::vector<IndexData::Index>  &irm) = 0;

    const TrickModeConfiguration &getConfiguration() {
        return m_trickModeConfiguration;
    }
protected:
    explicit TrickModeFilter(const TrickModeConfiguration &trickModeConfiguration) :
        m_trickModeConfiguration(trickModeConfiguration) {
    }

    TrickModeFilter() {}

    virtual ~TrickModeFilter() {}

private:
    TrickModeConfiguration m_trickModeConfiguration;
};

#endif

} // namespace trick_mode

} // namespace abr

#endif
