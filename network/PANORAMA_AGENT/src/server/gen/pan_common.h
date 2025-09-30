/*
Copyright (c) NDS Limited 2011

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
 * pan_common.h - what every PANORAMA_AGENT server module have to know!
 */

#ifndef PAN_COMMON_H
#define PAN_COMMON_H

#include "system_common.h"
#include "pan_status.h"
#include "panos.h"
#include "pan_err.h"
#include "pan_utils.h"

#include "pan_utils.h"

extern int g_init_flag;

#define ARRAY_SIZE(A) (sizeof(A)/sizeof((A)[0]))
#define MZERO(x) memset(&(x), 0, sizeof(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) >= (b) ? (a) : (b))

#endif /* PAN_COMMON_H */


