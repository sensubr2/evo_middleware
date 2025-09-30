 /*
	Copyright (c) NDS Limited 2013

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
	pan_db based data source
*/

#ifndef _DBDS_H_
#define _DBDS_H_

#include "panmw.h"

SYSTEM_STATUS DBDS_Init(void);
void DBDS_Term(void);

extern struct PAN_DataSource_Tag dbDs;

#endif /*_DBDS_H*/

