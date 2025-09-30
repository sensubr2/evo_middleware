/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
/*
Author :- Srinivasa Raghavan. Srinivasar@nds.com
*/

#ifndef _MAG_TYPES_H_
#define _MAG_TYPES_H_

#include "system_common.h"
#include "mag_common.h"
#include "systemstring.h"

typedef unsigned int  MAG_UINT32;
typedef int  MAG_INT32;
typedef signed char MAG_BYTE;
typedef signed short  MAG_SHORT;
typedef unsigned char MAG_UBYTE;
typedef unsigned short MAG_USHORT;

typedef signed long MAG_LONG;
typedef unsigned long MAG_ULONG;
typedef void* MAG_COOKIE;

 /*! \brief boolean types */
 typedef enum MAG_bool
 {
     MAG_FALSE,
     MAG_TRUE
 } MAG_BOOL;

typedef SYSTEM_STATUS  MAG_STATUS;

/*! @brief Handle to a string defined using the SYSTEM STRING library. */
typedef SYSTEMSTRING_Handle MAG_SYSTEM_STRING;

/*! @brief Structure used to set variable length string. */
typedef struct MAG_PLAIN_STRING_
{
    char       *pString;        /*!< @brief Pointer to the pString. */
    uint32_t    string_len;     /*!< @brief Length of the pString in bytes. */
}MAG_PLAIN_STRING;

typedef enum MAG_STRING_TYPE_
{
    MAG_STRING_TYPE_UNDEF          = 0,  /*!< @brief Undefined String type. */
    MAG_STRING_TYPE_PLAIN_STRING   = 1,  /*!< @brief Character Pointer used to set strings. */
    MAG_STRING_TYPE_SYSTEM_STRING  = 2,  /*!< @brief System String Library used to set strings. */
    MAG_STRING_TYPE_LAST_VALUE     = 3,  /*!< @brief Last Value of String Type. */
}MAG_STRING_TYPE;

/*! @brief Structure used for setting string-type Search Parameters or Result fields. */
typedef struct MAG_STRING_DATA_
{
    MAG_STRING_TYPE string_type;                   /*!< @brief String Type set in the union. */

    /*! @brief String Data. */
    union
    {
        MAG_PLAIN_STRING  plain_string;            /*!< @brief Variable Length String. */
        MAG_SYSTEM_STRING system_string;           /*!< @brief String defined using SYSTEM STRING Library. */
    }string_data;
}MAG_STRING_DATA;

#endif

