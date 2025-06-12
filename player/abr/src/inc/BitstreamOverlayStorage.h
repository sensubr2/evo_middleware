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
#ifndef BITSTREAMOVERLAYSTORAGE_H
#define BITSTREAMOVERLAYSTORAGE_H

namespace bitstream {

/**
 * When overlaying a storage type, then represent the underlying type only 
 * without allocating space for the data.
 */
template<typename T>
struct OverlayStorage : T {
  typedef T EncapsulatedType;
};

} // namespace bitstream

#endif
