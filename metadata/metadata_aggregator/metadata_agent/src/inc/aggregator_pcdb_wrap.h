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
#ifndef _AGGGREGATOR_PCDB_WRAP_H
#define _AGGGREGATOR_PCDB_WRAP_H

#include "magtype.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CLIENT_NAME_LEN    (20u)

/* Callback registerd by clients to get the DB ready notification when
   PVR entry mode is received by XINIT component */
typedef MAG_STATUS (*MAG_HANDLE_DEV_ENTRY_MODE)(void *params);

/* Structure used to pass the request params in interface Mag_RegisterForDBReady */
typedef struct
{
    MAG_UBYTE client_name[MAX_CLIENT_NAME_LEN];     /* Client name to be used for registratio */
    MAG_HANDLE_DEV_ENTRY_MODE callback;             /* Client callback to notify the mode change */
    void *params;                                   /* Function args to be passed in callback */
}MAG_DB_NOTIFICATION_REG_PARAMS;


MAG_STATUS Mag_RegisterForDBReady(MAG_DB_NOTIFICATION_REG_PARAMS *req_params);

#ifdef __cplusplus
};
#endif

#endif

