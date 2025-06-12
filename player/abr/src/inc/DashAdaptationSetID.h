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
#ifndef DASHADAPTATIONSETID_H
#define DASHADAPTATIONSETID_H

#include "ABR.h"
#include "PortableObjects.h"

namespace abr {

namespace dash {

/**
 * A structure to identify an AdaptationSet
 */
struct DashAdaptationSetID : Allocatable {
    /// This is the id (if any) of the adaptation set as specified in the MPD
    porting::string m_id;

    /// This is the contentType of the adaptation set, as specified in the MPD
    porting::string m_contentType;

    /// This is the associated language (if any) as specified in the MPD
    porting::string m_lang;

    //codec
    porting::string m_codec;

    // Whether the AdaptationSet has property set indicating it is a i-frame adaptation or not
    Primitive<ABR_DASH_TRICKMODE_TYPE, ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS> m_dashTrickModeType;

    // flags indicating adaptation set properties from extMediaData
    Primitive<uint32_t> m_flags;

    porting::string toString() {
        return m_contentType + ":" + m_lang + ":" + m_codec;
    }
};

} // namespace dash

} // namespace abr

#endif
