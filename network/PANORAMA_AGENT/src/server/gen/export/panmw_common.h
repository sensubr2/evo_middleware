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

#ifndef PANMW_COMMON_H
#define PANMW_COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include "libpan.h"

#define PAN_PARAM_MAX_STRLEN (256U)

/* PAN_PARAM_VAL definition */
typedef union PAN_ABSTRACT_DATA_STORAGE_TAG {
	/*primitive datatypes:*/
	int32_t int32;
	uint32_t uint32;
	bool boolean;
	char* string; /* null ('\0') terminated buffer at most PAN_PARAM_MAX_STRLEN long including the terminator */
	time_t dateTime;
	PAN_ENUM panEnum;
	char* hexbinary;
	/*pointers to diffrent structs (defined above): //enable those members only when needed
	//uint64_t* uint64;*/
} PAN_ABSTRACT_DATA_STORAGE;

typedef PAN_ABSTRACT_DATA PAN_ATTR_VAL;

#endif /* ifndef PANMW_COMMON_H */
