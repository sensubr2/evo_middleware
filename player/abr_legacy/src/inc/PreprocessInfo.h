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
#ifndef PREPROCESSINFO_H
#define PREPROCESSINFO_H

#include "ABR_legacy.h"
#include "EncryptionMethod.h"
#include "InitializationVector.h"
#include "Primitive.h"

namespace legacy_abr {

/**
 * A structure to hold preprocess information
 */
struct PreprocessInfo {
    
    /**
     * Default constructor
     */
    PreprocessInfo();
    
    /**
     * Construct from API equivalent
     * @param abrPreprocessInfo The equivalent API structure
     */
    PreprocessInfo(const DEPRECATED_ABR_PREPROCESS_INFO &abrPreprocessInfo);
     
    /**
     * Conversion operator for API equivilent.
     * @return ABR_PREPROCESS_INFO representation of this struct.
     */
    operator DEPRECATED_ABR_PREPROCESS_INFO() const;
    
    /**
     * A method to clear the data
     */
    void clear();

    /// The encryption method marked in the downloadable segment.
    Primitive<crypt::EncryptionMethod, crypt::ENCRYPTION_METHOD_UNKNOWN> m_encryptionMethod;
    /// Current ECM polarity.
    Primitive<bool> m_oddPolarity;
    /// Current IV value.
    crypt::InitializationVector m_iv;
    /// Current section info flag.
    Primitive<int, DEPRECATED_ABR_CLEAR_FLAGS_ENCRYPTED_SECTION> m_sectionInfoFlag;
    /// The first pts from the segment
    Primitive<DEPRECATED_ABR_PTS_90_KHZ, DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED> m_referencePts;
    /// The stream Id
    Primitive<int, 0> m_streamId;
    /// The key ID used to encrypt the content
    porting::vector<unsigned char> m_keyId;
    

};

}   // namespace abr

#endif
