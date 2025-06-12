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
#ifndef ENDIANNESS_H
#define ENDIANNESS_H

// Set up the ABR_ENDIAN_TYPE preprocessor symbol as either ABR_IS_BIG_ENDIAN or 
// ABR_IS_LITTLE_ENDIAN. Trying to set the endianess as both big and little will
// generate a compiler error.

#define ABR_IS_BIG_ENDIAN 1
#define ABR_IS_LITTLE_ENDIAN 2

#if defined IS_BIG_ENDIAN
  #if !defined ABR_ENDIAN_TYPE
    #define ABR_ENDIAN_TYPE ABR_IS_BIG_ENDIAN
  #else 
    #error Endian type defined as both big and little
  #endif
#endif 

#if defined IS_LITTLE_ENDIAN
  #if !defined ABR_ENDIAN_TYPE
    #define ABR_ENDIAN_TYPE ABR_IS_LITTLE_ENDIAN
  #else 
    #error Endian type defined as both big and little
  #endif
#endif 

// If neither big endian nor little endian is defined...
#if !defined ABR_ENDIAN_TYPE
  // For MSVC assume Intel and use little endian
  #if defined _MSC_VER
    #define ABR_ENDIAN_TYPE ABR_IS_LITTLE_ENDIAN
    // make sure checking for ABR_ENDIAN_TYPE and IS_LITTLE_ENDIAN agree
    #define IS_LITTLE_ENDIAN
    // ABR code should always check for (ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN) 
    // instead of defined(IS_LITTLE_ENDIAN)
  #else
    #error Neither ABR_BIG_ENDIAN or ABR_LITTLE_ENDIAN defined.
  #endif
#endif

#endif
