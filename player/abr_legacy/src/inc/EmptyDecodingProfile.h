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
#ifndef EMPTYDECODINGPROFILE_H
#define EMPTYDECODINGPROFILE_H

namespace bitstream {

struct EmptyDecodingProfile {
  template<typename EVType, typename Parser, typename S>
  bool preDecode(const EVType, Parser &, S &) {
    return true;
  } 

  template<typename EVType, typename Parser, typename S>
  bool postDecode(const EVType, Parser &, S &) {
    return true;
  } 

  template<typename EVType, typename Parser, typename S>
  bool postVectorEntryDecode(const EVType evType, Parser &parser, S &s) {
      return true;
  }
};

}

#endif

