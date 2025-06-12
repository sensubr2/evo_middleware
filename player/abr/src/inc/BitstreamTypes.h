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
#ifndef BITSTREAMTYPES_H
#define BITSTREAMTYPES_H

#include "CompilerAssertion.h"
#include "Endianness.h"
#include "PortableObjects.h"

#ifdef __GNUC__
#include <arpa/inet.h>
#endif

#define ONE_BYTE_SHIFT (8)
#define THREE_BYTE_SHIFT (24)
#define FIVE_BYTE_SHIFT (40)
#define SEVEN_BYTE_SHIFT (56)

#define MASK_BITS_24_TO_31_L (0xFF000000L)
#define MASK_BITS_16_TO_23_L (0x00FF0000L)
#define MASK_BITS_8_TO_15_L  (0x0000FF00L)
#define MASK_BITS_0_TO_7_L   (0x000000FFL)

#define MASK_BITS_56_TO_63_LL (0xFF00000000000000LL)
#define MASK_BITS_48_TO_55_LL (0x00FF000000000000LL)
#define MASK_BITS_40_TO_47_LL (0x0000FF0000000000LL)
#define MASK_BITS_32_TO_39_LL (0x000000FF00000000LL)
#define MASK_BITS_24_TO_31_LL (0x00000000FF000000LL)
#define MASK_BITS_16_TO_23_LL (0x0000000000FF0000LL)
#define MASK_BITS_8_TO_15_LL  (0x000000000000FF00LL)
#define MASK_BITS_0_TO_7_LL   (0x00000000000000FFLL)

namespace bitstream {

/**
 * Swap endianness of a 16 bit variable.
 * Required for WINFAMILY_API_APP as ntohs and htons are not supported on that platform.
 * @param[in,out] x Address of variable to swap the endianness of
**/
inline void endian_swap(abr::porting::uint16_t &x)
{
    x = static_cast<abr::porting::uint16_t>(
        ((x >> ONE_BYTE_SHIFT) & MASK_BITS_0_TO_7_L) |
        ((x << ONE_BYTE_SHIFT) & MASK_BITS_8_TO_15_L)
        );
}

/**
 * Swap endianness of a 32 bit variable.
 * Required for WINFAMILY_API_APP as ntohs and htons are not supported on that platform.
 * @param[in,out] x Address of variable to swap the endianness of
**/
inline void endian_swap(abr::porting::uint32_t &x)
{
    x = static_cast<abr::porting::uint32_t>(
    		((x>>THREE_BYTE_SHIFT) & MASK_BITS_0_TO_7_L) |
        	((x<<ONE_BYTE_SHIFT) & MASK_BITS_16_TO_23_L) |
        	((x>>ONE_BYTE_SHIFT) & MASK_BITS_8_TO_15_L) |
        	((x<<THREE_BYTE_SHIFT) & MASK_BITS_24_TO_31_L)
        );
}

/**
 * Swap endianness of a 64 bit variable.
 * Required for WINFAMILY_API_APP as ntohs and htons are not supported on that platform.
 * @param[in,out] x Address of variable to swap the endianness of
**/
inline void endian_swap(abr::porting::uint64_t &x)
{
    x = ((x>>SEVEN_BYTE_SHIFT) & MASK_BITS_0_TO_7_LL) |
        ((x<<FIVE_BYTE_SHIFT) & MASK_BITS_48_TO_55_LL) |
        ((x<<THREE_BYTE_SHIFT) & MASK_BITS_40_TO_47_LL) |
        ((x<<ONE_BYTE_SHIFT)  & MASK_BITS_32_TO_39_LL) |
        ((x>>ONE_BYTE_SHIFT)  & MASK_BITS_24_TO_31_LL) |
        ((x>>THREE_BYTE_SHIFT) & MASK_BITS_16_TO_23_LL) |
        ((x>>FIVE_BYTE_SHIFT) & MASK_BITS_8_TO_15_LL) |
        ((x<<SEVEN_BYTE_SHIFT) & MASK_BITS_56_TO_63_LL);
}
/**
 * Provides a common base class and empty pre-commit and post-read
 * implementations for any basic storage type.
 */
struct BasicStorageType {
  /**
   * Empty inlined pre-commit hook.
   * Called prior to committing a value write to the bitstream.
   */
  template<typename T>
  void preCommit(T &) {}

  /**
   * Empty inlined post-commit hook.
   * Called after a value has been read from the bitstream.
   */
  template<typename T>
  void postRead(T &) {}
};

/**
 * Provides storage for a UIMSBF type.
 * @param sizeBits The number of bits the UIMSBF value occupies.
 */
template<int sizeBits>
struct Uimsbf : BasicStorageType, CompilerAssertion<(sizeBits > 0)> {
  enum {
      /// The size of the type is always compile time deducible.
      SIZE_IS_STATICALLY_DEDUCIBLE = 1,
      /// The size in bits can be derived statically.
      SIZE_BITS = sizeBits
  };

  /**
   * Return the size of the type in bits.
   * @return The size of the type in bits.
   */
  int getSizeBits() const {
    return SIZE_BITS;
  }

  /**
   * The total size of the type in bits.
   * Since the type is a basic storage type, the return value is always the
   * same as SIZE_BITS.
   * @return The size of the type in bits.
   */
  int totalSizeBits() const {
    return SIZE_BITS;
  }

  /**
   * Required implementation of pre-commit for all 8 bit storage.
   * No processing is required for 8 bit storage.
   */
  void preCommit(abr::porting::uint8_t &) {
      // Do nothing.
  }

  /**
   * Required implementation of post-read for all 8 bit storage.
   * No processing is required for 8 bit storage.
   */
  void postRead(abr::porting::uint8_t &) {
      // Do nothing.
  }

  /**
   * Localises values contained in 16 bit storage.
   * Can't use htons for this as it is not supported in WINAPI_FAMILY_APP i.e. Windows 8 apps
   * @param v The value to localise.
   */
  void preCommit(abr::porting::uint16_t &v) {
#if ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN
    endian_swap(v);
#else
    v = v;
#endif
  }

  /**
   * Localises values contained in 16 bit storage.
   * @param v The value to localise.
   */
  void postRead(abr::porting::uint16_t &v) {
#if ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN
    endian_swap(v);
#else
    v = v;
#endif
  }

  /**
   * Localises values contained in 32 bit storage.
   * @param v The value to localise.
   */
  void preCommit(abr::porting::uint32_t &v) {
#if ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN
    endian_swap(v);
#else
    v = v;
#endif
  }

  /**
   * Localises values contained in 32 bit storage.
   * @param v The value to localise.
   */
  void postRead(abr::porting::uint32_t &v) {
#if ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN
    endian_swap(v);
#else
    v = v;
#endif
  }

  /**
   * Localises values contained in 64 bit storage.
   * @param v The value to localise.
   */
  void preCommit(abr::porting::uint64_t &v) {
#if ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN
    endian_swap(v);
#else
    v = v;
#endif
  }

  /**
   * Localises values contained in 64 bit storage.
   * @param v The value to localise.
   */
  void postRead(abr::porting::uint64_t &v) {
#if ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN
    endian_swap(v);
#else
    v = v;
#endif
  }
};

/**
 * Base type tag for any BSLBF type.
 * Everything that is derived from this struct will have a Bslbf interface and
 * behaviours, regardless of size.
 */
struct BslbfType : BasicStorageType {};


/**
 * Provides storage for a BSLBF type.
 * @param sizeBits The number of bits the BSLBF value occupies.
 */
template<int sizeBits>
struct Bslbf : BslbfType, CompilerAssertion<(sizeBits > 0)> {
  enum {
      /// The size is always statically deducible.
      SIZE_IS_STATICALLY_DEDUCIBLE = 1,
      /// The statically deducible size of this type in bits.
      SIZE_BITS = sizeBits
  };

  /**
   * Return the size of the type in bits.
   * @return The size of the type in bits.
   */
  int getSizeBits() const {
    return SIZE_BITS;
  }

  /**
   * The total size of the type in bits.
   * Since the type is a basic storage type, the return value is always the
   * same as SIZE_BITS.
   * @return The size of the type in bits.
   */
  int totalSizeBits() const {
    return SIZE_BITS;
  }
};

} // namespace bitstream

#endif

