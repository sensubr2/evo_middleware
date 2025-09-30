/*Copyright (c) NDS Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef __EVO_PAN_H__
#define __EVO_PAN_H__

#include "pan_common.h"

SYSTEM_STATUS EVO_PAN_Init(void);
void EVO_PAN_Term(void);
#define PAN_DB_FILE_PATH_LEN (256U)
#define PAN_SET_FILE_PATH_LEN (256U)

#ifdef UPDATE_PANORAMA_SERVERS_PORT
#define PAN_DYN_OP_PORT_FILENAME "/port.db"
#define MAX_PORT_LENGTH 50
#define INVALID_FD -1
#define MAX_FILENAME 100
#endif

#endif /* __EVO_PAN_H__ */

