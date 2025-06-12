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
#ifndef ENCRYPTIONMETHOD_H
#define ENCRYPTIONMETHOD_H

namespace abr {

namespace crypt {

/**
 * The method of encryption used on a section of content if known.
 */
enum EncryptionMethod {
    /** No encyrption method has been specified. */
    ENCRYPTION_METHOD_UNKNOWN,
    /** Clear content has been specified. */
    ENCRYPTION_METHOD_NONE,
    /** The encryption method specified is AES-128. */
    ENCRYPTION_METHOD_AES_128,
    /** The encryption method specified is sample encryption. */
    ENCRYPTION_METHOD_SAMPLE_AES
};

/// Cyper block length of AES_128
const abr_uint32_t AES_128_CYPHER_BLOCK_LENGTH = 16;

} // namespace crypt

} // namespace abr

#endif

