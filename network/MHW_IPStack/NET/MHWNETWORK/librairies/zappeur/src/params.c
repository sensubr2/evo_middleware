/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: params.c,v 1.3 2006/09/06 12:10:09 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 05 Septembre 2006 (15:34) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
#ifdef USE_IP_NATIF_ZAPPER
#ifndef MANUFACTURER_NETWORK
#include "params.h"

/**
 *
 */
#ifdef CABLE_FREQ
#define FREQ_ 191500000
#else /* !CABLE_FREQ */
#define FREQ_ 1000000000
#endif /* CABLE_FREQ */

premiere_service test_service [4] = {
  {
	FREQ_,
	6953,       /* pid_outer. hard coded in stream */
	{160},   /* pid video inner. hard coded in stream */
	{161},   /* pid audio inner. hard coded in stream */
	{120},      /* pid outer video. hard coded in stream */
	{121}       /* pid outer audio. hard coded in stream */
  },
  {
	FREQ_,
	6954,       /* pid_outer. hard coded in stream */
	{100},   /* pid video inner. hard coded in stream */
	{101},   /* pid audio inner. hard coded in stream */
	{120},      /* pid outer video. hard coded in stream */
	{121}       /* pid outer audio. hard coded in stream */
  },
  {
	FREQ_,
	6956,       /* pid_outer. hard coded in stream */
	{100},   /* pid video inner. hard coded in stream */
	{101},   /* pid audio inner. hard coded in stream */
	{120},      /* pid outer video. hard coded in stream */
	{121}       /* pid outer audio. hard coded in stream */
  },
  {
	FREQ_,
	6957,       /* pid_outer. hard coded in stream */
	{100},   /* pid video inner. hard coded in stream */
	{102},   /* pid audio inner. hard coded in stream */
	{120},      /* pid outer video. hard coded in stream */
	{121}       /* pid outer audio. hard coded in stream */
  }
};

int test_scenario_index = 0;
int test_scenario [TEST_SCENARIO_LENGTH] = {
  NORMALE_SERVICE,
  LOOP_SERVICE_6,
  LOOP_SERVICE_4,
  LOOP_SERVICE_10
};

#ifdef CABLE_FREQ
/* QPSK specific */
unsigned char D_SYMB     = 0x01; /* 6,875 MSymb/s */ 
unsigned char POLAR      = 0x01; /* horizonale */
unsigned char CMD_AUX    = 0x01; /* active */
unsigned char ALIM_LNB   = 0x00; /* interne */
unsigned char IQ_MODE    = 0x01; /* Inverse in NDS France normale */
unsigned char RF_SWITCH  = 0x00; /* INPUT_0 */
unsigned char TRELLIS    = 0x00; /* not used */
unsigned char DVB_PSK    = 0x00; /* DVB_S */
unsigned char ROLL_OFF   = 0x02; /* 0,35 */
unsigned char CODING_MOD = 0x00; /* CCM */
unsigned char FEC_FRAME  = 0x00; /* 16 K */

/**
 * common to both OFDM and QPSK
*/
unsigned char C_CODE   = 0x03; /* 3/4 */
unsigned char CAR_TYPE = 0x00;
#else /* !CABLE_FREQ */
/* QPSK specific */
unsigned char D_SYMB     = 0x02; /* 27,5 MSymb/s */ 
unsigned char POLAR      = 0x00; /* Verticale */
unsigned char CMD_AUX    = 0x00; /*  */
unsigned char ALIM_LNB   = 0x00; /* interne */
unsigned char IQ_MODE    = 0x00; /* normale */
unsigned char RF_SWITCH  = 0x00; /* INPUT_0 */
unsigned char TRELLIS    = 0x00; /* not used */
unsigned char DVB_PSK    = 0x00; /* DVB_S */
unsigned char ROLL_OFF   = 0x02; /* 0,35 */
unsigned char CODING_MOD = 0x00; /* CCM */
unsigned char FEC_FRAME  = 0x00; /* 16 K */

/**
 * common to both OFDM and QPSK
*/
unsigned char C_CODE   = 0x02; /* 3/4 */
unsigned char CAR_TYPE = 0x00;
#endif /* CABLE_FREQ */

#endif /* MANUFACTURER_NETWORK */
#endif /* USE_IP_NATIF_ZAPPER */
