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

/*
	Data Collection Framework API
*/

#ifndef _MWDS_H_
#define _MWDS_H_


SYSTEM_STATUS MWDS_Init(void);

SYSTEM_STATUS PROJ_DS_Init(void);
void PROJ_DS_Term(void);

/* FUTURE
	Current design takes into account the following optional extensions:
	1. Aggregation of data into bundled queries in order to optimize data access and integrity
	2. Support more trap functionality such as value-change listener
	3. Async model - it is possible that async limitations will require additional functionality
		to be supported.
	4. Trap event data - currently no info is accessible through this object, it is rather a placeholder.
		When a true need comes up it will be added.
*/

#endif /*_MWDS_H*/
