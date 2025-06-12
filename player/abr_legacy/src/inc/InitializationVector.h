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
#ifndef INITIALIZATIONVECTOR_H
#define INITIALIZATIONVECTOR_H

#include "AbrCommon.h"
#include "Primitive.h"

namespace legacy_abr {

namespace crypt {

/**
 * Interprets and stores an IV in binary form.
 */
class InitializationVector : public porting::vector<unsigned char> {
public:
  enum IvEncoding {
      /// The encoding of the provided IV is in binary form.
      IV_ENCODING_PLAIN,
      /// The encoding of the provided IV is hex encoded.
      IV_ENCODING_HEX,
      /// The encoding of the provided ID is derived from a sequence number.
      IV_ENCODING_SEQUENCE_NUMBER
  };

  /**
   * Initialize as an empty initialization vector.
   */
  InitializationVector();

  /**
   * Initialize IV value from an encoded character array.
   * @param encoding Type representing the encoding used for content.
   * @param data The content to interpret.
   */
  template<typename T1, typename T2>
  InitializationVector(const T1 encoding, const T2 &data);

  /**
   * An enumeration holding parse statuses for IV formats.
   */
  enum IvParseStatus {
      /// Parsing of the IV was successful.
      IV_PARSE_OK,
      /// There was a warning whilst parsing the IV.
      IV_PARSE_WARNING,
      /// There was an error whilst parsing the IV.
      IV_PARSE_ERROR
  };

  /**
   * Return the parse status.
   * @return The status from the IV parsing.
   */
  IvParseStatus getParseStatus() const;

  /**
   * @brief toString
   * @return a string representation of the IV
   */
  porting::string toString() const;

private:

  /// The parse status of the IV.
  Primitive<IvParseStatus, IV_PARSE_OK> m_parseStatus;
};

} // namespace crypt

} // namespace abr

#include "InitializationVectorInline.h"

#endif

