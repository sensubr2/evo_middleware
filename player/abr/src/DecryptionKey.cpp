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
#include "DecryptionKey.h"

namespace abr {

namespace crypt {

DecryptionKey::DecryptionKey(const EncryptionMethod &encryptionMethod, const Uri &keyUri, InitializationVector &initializationVector, const KeyTagStrings& keyTagStrings) 
    : m_encryptionMethod(encryptionMethod), m_keyUri(keyUri), m_keyTagStrings(keyTagStrings) {
    // Steal the IV, rather than copy it.
    m_initializationVector.swap(initializationVector);
}

bool operator==(const DecryptionKey &l, const DecryptionKey &r) {
    return
        l.m_encryptionMethod == r.m_encryptionMethod &&
        static_cast<porting::string>(l.m_keyUri) == static_cast<porting::string>(r.m_keyUri) &&
        l.m_initializationVector == r.m_initializationVector;
}

bool operator!=(const DecryptionKey &l, const DecryptionKey &r) {
    return !(l == r);
}

} // namespace crypt

} // namespace abr // LCOV_EXCL_LINE

