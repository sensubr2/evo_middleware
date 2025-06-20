/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#include "system_common.h"

#ifndef RNC_SOFT_LAUNCH_H_
#define RNC_SOFT_LAUNCH_H_
/** @cond PRIVATE_API */

/**
  * @addtogroup RNC_API
  * @{
  */

#ifdef __cplusplus
extern "C"
{
#endif

#define RNC_OP_PORT_FILENAME "/mnt/flash/port.db"
#define RNC_OP_PORT_FILE_PATH_LEN (256U)

typedef enum RNC_UTIL_HANDLE_SOFT_LAUNCH_Tag
{
    RNC_UTIL_HANDLE_SOFT_LAUNCH_ENABLE = 0,
    RNC_UTIL_HANDLE_SOFT_LAUNCH_DISABLE = 1,
    RNC_UTIL_HANDLE_SOFT_LAUNCH_INVALID = 0xFFFF
} RNC_UTIL_HANDLE_SOFT_LAUNCH;

SYSTEM_STATUS RNC_UTILS_HandleSoftLaunch(RNC_UTIL_HANDLE_SOFT_LAUNCH op);

#ifdef __cplusplus
};
#endif

#endif /*RNC_SOFT_LAUNCH_H_*/
