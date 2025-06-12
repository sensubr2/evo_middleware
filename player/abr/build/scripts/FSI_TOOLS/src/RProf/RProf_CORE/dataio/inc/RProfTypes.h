/*
 *     Copyright (c) NDS Limited 2005-2010
 *
 *     P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *     The copyright of this code and related documentation together with
 *     any other associated intellectual property rights are vested in
 *     NDS Limited and may not be used except in accordance with the terms
 *     of the licence that you have entered into with NDS Limited.
 *     Use of this material without an express licence from NDS Limited
 *     shall be an infringement of copyright and any other intellectual
 *     property rights that may be incorporated with this material.
 *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#ifndef __RPROF_TYPES_H__
#define __RPROF_TYPES_H__

typedef enum
{
//	RPROF_BOOL_TYPE = 1,
	RPROF_CHAR_TYPE = 2,
	RPROF_SHORT_TYPE = 3,
	RPROF_INT_TYPE = 4,
	RPROF_FLOAT_TYPE = 5,
//	RPROF_LONG_TYPE = 6,
//	RPROF_DOUBLE_TYPE = 7,
	RPROF_CSTRING_TYPE = 8,
	RPROF_TIME_TYPE = 9,/*rprof_time_t*/
	RPROF_ENUM_TYPE = 10,/*int*/
}rprof_field_type;

typedef struct 
{
	int minutes;/*will be sent in 32 bits*/
	char seconds;/*will be sent in 6 bits*/
	short millis;/*will be sent in 10 bits*/
}rprof_time_t;

#endif
