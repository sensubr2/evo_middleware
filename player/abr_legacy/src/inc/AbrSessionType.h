/*
 * Copyright (c) 2011: NDS Limited 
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
#ifndef ABRSESSIONTYPE_H
#define ABRSESSIONTYPE_H

#include "ABR_legacy.h"

namespace legacy_abr {

/**
 * This is a little wrapper class to sort out the various session types
 * and avoid lots of "if this or that or this" logic in the codebase
 */
class AbrSessionType {
public:
    
    /**
     * Constructor
     * @param sessionEnum The enumerated session type
     */
    AbrSessionType(const DEPRECATED_ABR_SESSION_TYPE sessionEnum);

    /**
     * Return the type of session, either playback (whether or not PDL) or download
     * @return either ABR_SESSION_TYPE_PLAYBACK or ABR_SESSION_TYPE_DOWNLOAD
     */
    operator DEPRECATED_ABR_SESSION_TYPE() const;
    
    /**
     * Return a flag indicating if this is a playback session or not
     * @return a flag indicating if this is a playback session or not
     */
    bool isPlaybackSession() const;
    
    /**
     * Return a flag indicating if this is a download session or not
     * @return a flag indicating if this is a download session or not
     */
    bool isDownloadSession() const;
    
private:

    /// The session type enumeration
    const DEPRECATED_ABR_SESSION_TYPE m_sessionEnum;
};

}   // namespace legacy_abr

#include "AbrSessionTypeInline.h"

#endif
