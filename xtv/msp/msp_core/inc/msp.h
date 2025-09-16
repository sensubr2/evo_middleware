/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Media Session Provider (MSP)
*  File Name			:	msp.h
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Initialisation routines declaration.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef MSP_H
#define MSP_H

#ifdef __cplusplus
extern "C" {
#endif

int MSP_Init (void);
void MSP_Task (void *pvArg);

const char* MSP_WhatComId(void);
const char* CommonUtils_WhatComId(void);
char * Msp_GetVersion(void);
#ifdef __cplusplus
}
#endif


#endif
