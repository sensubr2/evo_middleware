/*
Copyright (c) NDS Limited 2010

  P R O P R I E T A R Y & C O N F I D E N T I A L
  
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

*/

#ifndef  H_NDSTYPES                   
#define  H_NDSTYPES

#if !defined(_STDINT_H) && !defined(__stdint_h__) && !defined(__stdint_h) && !defined(_STDINT) && !defined(_GCC_STDINT_H)
    #if defined(CAPRJ_NO_STDINT_H) || defined(ST20R196) || defined(WIN32) || defined(WIN64)
        #include "nds_stdint.h"
    #else
        #include <stdint.h>
    #endif
#endif

/* This file contains the definitions of the standard NDS types */

typedef  uint8_t              NDS_UBYTE;
typedef  uint16_t             NDS_USHORT;
typedef  uint32_t             NDS_ULONG;
typedef  uintptr_t            NDS_UPOINTER;
typedef  NDS_UBYTE            NDS_BOOLEAN;

typedef  NDS_USHORT           NDS_STATUS;    

typedef  NDS_ULONG            NDS_STATUS32; 

#define STATUS_OK             (NDS_STATUS)0
#define STATUS_FAIL           (NDS_STATUS)1

#define NDS_TRUE              (NDS_BOOLEAN)1 
#define NDS_FALSE             (NDS_BOOLEAN)0 

#define NDS_INITIAL_UNDEFINED_BYTE_VALUE    0xFF

/* the following definitions are obsolete and are included for 
backward compatibility purpose only */
typedef  NDS_UBYTE            NDS_BYTE;    /* obsolete */

#endif /* H_NDSTYPES */
