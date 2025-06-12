/*
 * Copyright (c) 2013: NDS Limited 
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
 * $Id: EncryptionState.h 7011 2013-08-02 22:09:25Z boweng $
 */

#pragma once

/// An enumeration to indicate the known encryption state of the file
enum EncryptionState {
    ENCRYPTION_STATE_UNKNOWN,
    ENCRYPTION_STATE_CLEAR,
    ENCRYPTION_STATE_FILE,
};
