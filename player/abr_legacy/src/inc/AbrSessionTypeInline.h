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
#ifndef ABRSESSIONTYPEINLINE_H
#define ABRSESSIONTYPEINLINE_H

namespace legacy_abr {

inline AbrSessionType::AbrSessionType(const DEPRECATED_ABR_SESSION_TYPE sessionEnum) : m_sessionEnum(sessionEnum) {
}

inline AbrSessionType::operator DEPRECATED_ABR_SESSION_TYPE() const {
    return m_sessionEnum == DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD ? DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD : DEPRECATED_ABR_SESSION_TYPE_PLAYBACK;
}
    
inline bool AbrSessionType::isPlaybackSession() const {
    return m_sessionEnum != DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD;
}

inline bool AbrSessionType::isDownloadSession()const {
    return m_sessionEnum == DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD;
}

}   // namespace legacy_abr

#endif
