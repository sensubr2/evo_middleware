/***************************************************************************
 *     Copyright (c) 2003, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile:$
 * $brcm_Revision:$
 * $brcm_Date:$
 *
 * Module Description:	This file contains Broadcom NDS ICAM client test application.                     
 *
 * Revision History:
 *
 * $brcm_Log:$
 *
 *
 ***************************************************************************/
#ifndef BICM_CLI_UTIL_H__
#define BICM_CLI_UTIL_H__

#include "catest.h"

void InitVerifier(
		unsigned long  qwe, 
		unsigned long  asd,
		unsigned long  **pVersion
);

void InitVerifier2(
		unsigned long  qwe, 
		unsigned long  asd,
		unsigned long  **pVersion
);

void InitVerifier3(
		unsigned long  qwe, 
		unsigned long  asd,
		unsigned long  **pVersion
);

void InitVerifier4(
		unsigned long  qwe, 
		unsigned long  asd,
		unsigned long  **pVersion
);


void DoCADes1EcmIndividual();
void DoCA4FixedEcmIndividual();
void DoCAXtvPipIndividual();
void DoCA4Ecm2KeysIndividual();
void DoCA6DESIndividual();

void DoCAEcmSCR2Individual(unsigned long x_connection);
void DoCAScr2XtvIndividual();
void DoCA2keysXtvIndividual();
void DoCA2keysIndividual();
void DoCA1EcmIndividual();
void DoCAEcmCorruptIndividual();
void DoCAEmmEcmIndividual();


void DoCABurstEmmIndividual();
void DoCA12EmmIndividual();
void DoCAEmmNDSIndividual();
void DoCAEmmTidIndividual();
void DoCA5EmmIndividual();



void DoSC1Individual(unsigned int sc_id);
void DoSC2Individual(unsigned int sc_id);
void DoSC3Individual(unsigned int sc_id);
void DoSC4Individual(unsigned int sc_id);
void DoSC5Individual(unsigned int sc_id);
void DoSC6Individual(unsigned int sc_id);
void DoSC7Individual(unsigned int sc_id);
void DoSC8Individual(unsigned int sc_id);
void DoSC9Individual(unsigned int sc_id);

void DoT0SCReset(
      unsigned int sc_id
);

int Prompt();

void Prompt1(char * choice);

#endif /* BICM_CLI_UTIL_H__ */
