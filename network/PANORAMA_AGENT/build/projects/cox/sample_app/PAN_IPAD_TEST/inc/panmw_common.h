/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef PAN_COMMON_H
#define PAN_COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>

#define PAN_PARAM_MAX_STRLEN (256U)

/* PAN_PARAM_VAL definition */
typedef union PAN_ABSTRACT_DATA_STORAGE_TAG {
    /*primitive datatypes:*/
    int32_t int32;
    uint32_t uint32;
    bool boolean;
    char* string; /* null ('\0') terminated buffer at most PAN_PARAM_MAX_STRLEN long including the terminator */
    time_t dateTime;
    char* hexbinary;

    /*pointers to diffrent structs (defined above): //enable those members only when needed
    //uint64_t* uint64;*/
} PAN_ABSTRACT_DATA_STORAGE;

typedef uint8_t PAN_DATATYPE_t;
#define PAN_DATATYPE_null ((PAN_DATATYPE_t)0U)
#define PAN_DATATYPE_int32 ((PAN_DATATYPE_t)1U)
#define PAN_DATATYPE_uint32 ((PAN_DATATYPE_t)2U)
#define PAN_DATATYPE_boolean ((PAN_DATATYPE_t)3U)
#define PAN_DATATYPE_string ((PAN_DATATYPE_t)4U)
#define PAN_DATATYPE_dateTime ((PAN_DATATYPE_t)5U)
#define PAN_DATATYPE_hexbinary ((PAN_DATATYPE_t)6U)

typedef struct PAN_ABSTRACT_DATA_Tag{
    PAN_DATATYPE_t dt; /* data type, one of PAN_DATATYPE_* */
    PAN_ABSTRACT_DATA_STORAGE ds; 
} PAN_ABSTRACT_DATA;

typedef PAN_ABSTRACT_DATA_STORAGE PAN_PARAM_VAL;
typedef PAN_ABSTRACT_DATA PAN_ATTR_VAL;

/* PAN_PARAM definition */
typedef uint32_t PAN_PARAM;
#define PAN_PARAM_NULL ((PAN_PARAM)0U)

typedef int32_t PAN_PARAM_IVECTOR_t[4];
#define PAN_PARAM_IVECTOR_INITIALIZER {0,0,0,0}

#endif /* ifndef PAN_COMMON_H */
