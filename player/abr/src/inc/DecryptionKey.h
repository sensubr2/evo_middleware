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
#ifndef DECRYPTIONKEY_H
#define DECRYPTIONKEY_H

#include "AbrCommon.h"
#include "EncryptionMethod.h"
#include "InitializationVector.h"
#include "Uri.h"

namespace abr {

namespace crypt {

/**
 * Represents the decryption information associated with a given segment.
 */
struct DecryptionKey {
    typedef porting::vector<porting::string> KeyTagStrings;
    /**
     * Helper for member initialization at construction.
     * @param encryptionMethod The encryption method for this key.
     * @param keyUri The key URI for this key.
     * @param initializationVector The IV for this key.  Value empty on return.
     * @param keyTagStrings a string vector containing key tag strings.
     */
    DecryptionKey(const EncryptionMethod &encryptionMethod, const Uri &keyUri, InitializationVector &initializationVector, const KeyTagStrings& keyTagStrings = KeyTagStrings());

    /// The method of encryption used on the current content, if known.
    EncryptionMethod m_encryptionMethod;

    /// The Uri of the key file to retrieve for decryption.
    Uri m_keyUri;

    /// The initialization vector to use for decryption, if known.
    InitializationVector m_initializationVector;

    /// Key tag string 
    KeyTagStrings m_keyTagStrings;
};

/**
 * Equality operator for DecryptionKey.
 * @param l Left operand.
 * @param r Right operand.
 * @return True if l and r are identical.
 */
bool operator==(const DecryptionKey &l, const DecryptionKey &r);

/**
 * Inequality operator for DecryptionKey.
 * @param l Left operand.
 * @param r Right operand.
 * @return True if l and r aren't identical.
 */
bool operator!=(const DecryptionKey &l, const DecryptionKey &r);

} // namespace crypt

} // namespace abr

#endif

