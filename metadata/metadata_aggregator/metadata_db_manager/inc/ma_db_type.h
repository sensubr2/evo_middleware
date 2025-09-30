/*
   Copyright (c) NDS Limited Now part of Cisco: 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _MA_DB_TYPE_H_
#define _MA_DB_TYPE_H_

#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int  MA_DB_UINT32;
typedef int  MA_DB_INT32;
typedef signed char MA_DB_BYTE;
typedef signed short  MA_DB_SHORT;
typedef unsigned char MA_DB_UBYTE;
typedef unsigned short MA_DB_USHORT;

typedef signed long MA_DB_LONG;
typedef unsigned long MA_DB_ULONG;

 /*! \brief  boolean types */
 typedef enum MA_DB_bool
 {
     MA_DB_FALSE,
     MA_DB_TRUE
 } MA_DB_BOOL;

 typedef MA_DB_ULONG MA_DB_RESPONSE_HANDLE;

 typedef MA_DB_ULONG MA_DB_OBJECT_HANDLE;

 typedef SYSTEM_STATUS MA_DB_STATUS;

 #ifdef __cplusplus
};
#endif
#endif

