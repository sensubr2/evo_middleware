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

#include "PreprocessInfo.h"

namespace legacy_abr {

PreprocessInfo::PreprocessInfo() {
}

PreprocessInfo::PreprocessInfo(const DEPRECATED_ABR_PREPROCESS_INFO &abrPreprocessInfo) :
    m_oddPolarity(abrPreprocessInfo.ecmPolarity == 1),
    m_sectionInfoFlag(abrPreprocessInfo.sectionInfoFlag) {

    // Copy the initialisation vector
    unsigned int ivSize = abrPreprocessInfo.initialisationVectorLength;
    if(ivSize && abrPreprocessInfo.initialisationVector) {
        m_iv.assign(abrPreprocessInfo.initialisationVector, abrPreprocessInfo.initialisationVector + ivSize);
    }
    m_referencePts = abrPreprocessInfo.referencePts;
    m_streamId = abrPreprocessInfo.streamId;
    if(abrPreprocessInfo.keyIdLength != 0 && abrPreprocessInfo.keyId) {
        m_keyId.assign(abrPreprocessInfo.keyId, abrPreprocessInfo.keyId + abrPreprocessInfo.keyIdLength);
    }
}

PreprocessInfo::operator DEPRECATED_ABR_PREPROCESS_INFO() const {
    DEPRECATED_ABR_PREPROCESS_INFO info;
    info.ecmPolarity = static_cast<char>(m_oddPolarity ? 1 : 0);
    info.initialisationVector = m_iv.empty() ? NULL : &m_iv[0];
    info.initialisationVectorLength = m_iv.size();
    info.sectionInfoFlag = m_sectionInfoFlag;
    info.referencePts = m_referencePts;
    info.streamId = m_streamId;
    info.keyId = const_cast<unsigned char*>(m_keyId.empty() ? NULL : &m_keyId[0]);
    info.keyIdLength = m_keyId.size();
    return info;
}

void PreprocessInfo::clear() {
    m_iv.clear();
}

}   // namespace legacy_abr
