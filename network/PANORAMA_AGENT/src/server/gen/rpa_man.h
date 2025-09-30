/*
	Copyright (c) NDS Limited 2010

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
	Remote Protocol Adapter Manager API
*/
#ifndef _RPA_MAN_H_
#define _RPA_MAN_H_

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include "pan_common.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/*****************************************************************************\
  RPA_MAN Functions prototypes
\*****************************************************************************/
SYSTEM_STATUS RPA_MAN_Init(void);
SYSTEM_STATUS RPA_MAN_Term(void);

/*TODO ylevi: split each specific RPA functions to a separate file (only the RPA_MAN is allowed to call those functions)*/
/*****************************************************************************\
  TR069 RPA Functions prototypes
\*****************************************************************************/
SYSTEM_STATUS TR069_RPA_Init(void);
SYSTEM_STATUS TR069_RPA_Term(void);
void TR069_RPA_NotifyConReq(void *data);

/*****************************************************************************\
  SNMP RPA Functions prototypes
\*****************************************************************************/
SYSTEM_STATUS SNMP_RPA_Init(void);
SYSTEM_STATUS SNMP_RPA_Term(void);
void SNMP_RPA_NotifyConReq(void *data);

#endif /* _RPA_MAN_H_ */

