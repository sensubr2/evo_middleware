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
**  IDENTIFIER	 : $Id: params.h,v 1.1 2006/05/03 16:07:53 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 28 Avril 2006 (13:26) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#ifndef _H_PARAMS_H_
#define _H_PARAMS_H_

#define LOOP_SERVICE_NUMBER    1
#define REGULAR_SERVICE_NUMBER 1

typedef struct {
  unsigned long frequency;  /* 665997000 */
  unsigned short pid_outer;         /* hard coded in stream */
  unsigned short pid_inner_video[LOOP_SERVICE_NUMBER];  /* hard coded in stream */
  unsigned short pid_inner_audio[LOOP_SERVICE_NUMBER];  /* hard coded in stream */
  unsigned short pid_outer_video[REGULAR_SERVICE_NUMBER];  /* hard coded in stream */
  unsigned short pid_outer_audio[REGULAR_SERVICE_NUMBER];  /* hard coded in stream */
} premiere_service;
extern premiere_service test_service [];

#define LOOP_RATE_2  0
#define LOOP_RATE_4  1
#define LOOP_RATE_6  2
#define LOOP_RATE_10 3

/* x : {LOOP_RATE_2, LOOP_RATE_4, LOOP_RATE_6, LOOP_RATE_10} */
/* y : {service number} */
#define GET_FREQUENCY(x)         test_service[x].frequency
#define GET_PID_OUTER(x)         test_service[x].pid_outer
#define GET_INNER_PID_VIDEO(x,y) test_service[x].pid_inner_video[y]
#define GET_INNER_PID_AUDIO(x,y) test_service[x].pid_inner_audio[y]
#define GET_OUTER_PID_VIDEO(x,y) test_service[x].pid_outer_video[y]
#define GET_OUTER_PID_AUDIO(x,y) test_service[x].pid_outer_audio[y]

/* playAnyService argument */
#define NORMALE_SERVICE 0
#define LOOP_SERVICE_2  1
#define LOOP_SERVICE_4  2
#define LOOP_SERVICE_6  3
#define LOOP_SERVICE_10 4
#define TEST_SCENARIO_LENGTH 5
extern int test_scenario_index;
extern int test_scenario [];

/* QPSK specific */
extern unsigned char D_SYMB;
extern unsigned char POLAR;
extern unsigned char CMD_AUX;
extern unsigned char ALIM_LNB;
extern unsigned char IQ_MODE;
extern unsigned char RF_SWITCH;
extern unsigned char TRELLIS;
extern unsigned char DVB_PSK;
extern unsigned char ROLL_OFF;
extern unsigned char CODING_MOD;
extern unsigned char FEC_FRAME;

/**
 * common to both OFDM and QPSK
*/
extern unsigned char C_CODE;
extern unsigned char CAR_TYPE;

#endif /* _H_PARAMS_H_ */


