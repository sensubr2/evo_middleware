/***************************************************************
**
**  Broadcom Corp. Confidential
**  Copyright 2001 Broadcom Corp.  All Rights Reserved.
**
**  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED 
**  SOFTWARE LICENSE AGREEMENT  BETWEEN THE USER AND BROADCOM.  
**  YOU HAVE NO RIGHT TO USE OR EXPLOIT THIS MATERIAL EXCEPT 
**  SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
**
**  File:         catest.h
**  Description:  ICAM header file that contains test function 
**                prototypes
**  Created:      
**
**  REVISION:
**
**  $Log: $
**
**
*****************************************************************/
#ifndef CATEST_H
#define CATEST_H


typedef int BOOLEAN;


typedef unsigned char       UBYTE;        /* Unsigned  8 bit quantity  */

#if defined(LINUX) || defined(METROWERKS) || defined(UCOS)
typedef unsigned short int  USHORT;     /* Unsigned 16 bit quantity  */
#endif

typedef signed short int    SHORT;     /* Signed   16 bit quantity  */

#if defined(LINUX) || defined(METROWERKS) || defined(UCOS)
typedef unsigned long        ULONG;    /* Unsigned 32 bit quantity  */
#endif


typedef signed int          LONG;      /* Signed   32 bit quantity  */

typedef void *ARG;  /* from arg.c */

#if !defined(STATUS)
#define STATUS              NDS_STATUS
#endif

#if !defined(TRUE)
#define TRUE               1
#endif

#if !defined(FALSE)
#define FALSE               0
#endif


typedef enum _tid
{
  TID_ECM_EVEN = 0x80,
  TID_ECM_ODD,
  TID_EMM
} TID;


void WaitSec(UBYTE num_of_sec);   /* from catest1.c */


void DoSCTIMEOUT(unsigned int sc_id);

void DoSCTest(unsigned int sc_id);


#define _1SECOND_DELAY  1000000
void task_delay(unsigned int milliseconds);

char *NextArgString(ARG *arg_list);  /* from arg.c */

void DoT0SCReset(unsigned int sc_id);
int  DoSCReset(unsigned int sc_id);
int  DoSCReset2(unsigned int sc_id);
void DoSC1(unsigned int sc_id);
void DoSC2(unsigned int sc_id);
void DoSC3(unsigned int sc_id);
void DoSC4(unsigned int sc_id);
void DoSC5(unsigned int sc_id);
void DoSC6(unsigned int sc_id);
void DoSC7(unsigned int sc_id);
void DoSC8(unsigned int sc_id);
void DoSC9(unsigned int sc_id);
int DoSCRead1(unsigned int sc_id);
void DoSCRead2(unsigned int sc_id);
void DoSCRead3(unsigned int sc_id);
int  DoSCWrite1(unsigned int sc_id);
void DoSCWrite2(unsigned int sc_id);
void DoSCWrite3(unsigned int sc_id);
void DoSCWrite4(unsigned int sc_id);
void DoSCParity(unsigned int sc_id);
int DoSCFlowCtl1(unsigned int sc_id);
int DoSCFlowCtl2(unsigned int sc_id);
void DoSCNULL(unsigned int sc_id);
void DoSCNULLSW1(unsigned int sc_id);
void DoSCCOMPLEMENT(unsigned int sc_id);
void DoSCLongWait( unsigned int sc_id);
int  DoScCardRemovalTest(
      unsigned int sc_id, int in_count
);



void DoCAEmm1(ARG arg_list);
void DoCAEmm2(ARG arg_list);
void DoCAEmm3(ARG arg_list);

void DoCAEcm1(ARG arg_list);
void DoCAEcm2(ARG arg_list);
void DoCAEcm3(ARG arg_list);

void DoCAEmmTid (ARG arg_list);
void DoCAEmmNDS(ARG arg_list);
void DoCA12Emm(ARG arg_list);
void DoCABurstEmm(ARG arg_list);
void DoCAEmmLongEMM(ARG arg_list);
void DoCAEmmTest1(ARG arg_list);
void DoCAEmmTest2(ARG arg_list);
void DoCAEmmTest3(ARG arg_list);
void DoCAEmmTest4(ARG arg_list);
void DoCAEmmTest5(ARG arg_list);
void DoCAEmmTest6(ARG arg_list);
void DoCAEmmTest7(ARG arg_list);
void DoCAEmmTest8(ARG arg_list);
void DoCAEmmTest9(ARG arg_list);
void DoCAEmmTest10(ARG arg_list);
void DoCAEmmTest221(ARG arg_list);
void DoCAEmmTest222(ARG arg_list);
void DoCAEmmTest223(ARG arg_list);
void DoCAEmmTest224(ARG arg_list);
void DoCAEmmTest225(ARG arg_list);
void DoCAEmmTest226(ARG arg_list);
void DoCAEmmTest227(ARG arg_list);
void DoCAEmmTest228(ARG arg_list);
void DoCAEmmTest229(ARG arg_list);
void DoCAEmmTest230(ARG arg_list);
void DoCAEmmTest231(ARG arg_list);
void DoCAEmmTest232(ARG arg_list);
void DoCAEmmTest233(ARG arg_list);
void DoCAEmmTest234(ARG arg_list);
void DoCAEmmTest235(ARG arg_list);
void DoCAEmmTest236(ARG arg_list);
void DoCAEmmTest237(ARG arg_list);
void DoCAEmmTest238(ARG arg_list);
void DoCAEmmTest239(ARG arg_list);
void DoCAEmmTest240(ARG arg_list);
void DoCAEmmTest251(ARG arg_list);
void DoCAEmmTest262(ARG arg_list);
void DoCAEmmTest263(ARG arg_list);
void DoCAEmmTest274(ARG arg_list);
void DoCAEmmTest296(ARG arg_list);


void DoCAEcmSCR2( unsigned long x_connection);
void DoCAScr2Xtv(ARG arg_list);
void DoCA2keysXtv(ARG arg_list);
void DoCA2keys(ARG arg_list);
void DoCA1Ecm(ARG arg_list);
void DoCAEcmCorrupt(ARG arg_list);
void DoCAEcmTest401(void);
void DoCAEcmTest402(ARG arg_list);
void DoCAEcmTest403(ARG arg_list);
void DoCAEcmTest404(ARG arg_list);
void DoCAEcmTest405(ARG arg_list);
void DoCAEcmTest406(ARG arg_list);
void DoCAEcmTest407(ARG arg_list);
void DoCAEcmTest408(ARG arg_list);
void DoCAEcmTest409(ARG arg_list);
void DoCAEcmTest410(ARG arg_list);
void DoCAEcmTest411(ARG arg_list);
void DoCAEcmTest412(ARG arg_list);
void DoCAEcmTest413(ARG arg_list);
void DoCAEcmTest414(ARG arg_list);
void DoCAEcmTest415(ARG arg_list);
void DoCAEcmTest416(ARG arg_list);
void DoCAEcmTest417(ARG arg_list);
void DoCAEcmTest418(ARG arg_list);
void DoCAEcmTest419(ARG arg_list);
void DoCAEcmTest419(ARG arg_list);
void DoCAEcmTest420(ARG arg_list);
void DoCAEcmTest421(ARG arg_list);
void DoCAEcmTest422(ARG arg_list);
void DoCAEcmTest423(ARG arg_list);
void DoCAEcmTest424(ARG arg_list);
void DoCAEcmTest425(ARG arg_list);
void DoCAEcmTest426(ARG arg_list);
void DoCAEcmTest427(ARG arg_list);
void DoCAEcmTest431(ARG arg_list);
void DoCAEcmTest432(ARG arg_list);
void DoCAEcmTest433(ARG arg_list);
void DoCAEcmTest450(ARG arg_list);
void DoCAEcmTest451(ARG arg_list);
void DoCAEcmTest452(ARG arg_list);
void DoCAEcmTest453(ARG arg_list);
void DoCAEcmTest454(ARG arg_list);
void DoCAEcmDisableECMCorruption(ARG arg_list);
void DoCALongECM(ARG arg_list);
void DoCAEcmTest460(ARG arg_list);
void DoCAEcmTest480(ARG arg_list);
void DoCAEcmTest481(ARG arg_list);
void DoCAEcmTest482(ARG arg_list);
void DoCAEcmTest483(ARG arg_list);
void DoCAEcmTest484(ARG arg_list);
void DoCAEcmTest485(ARG arg_list);
void DoCAEcmTest486(ARG arg_list);
void DoCA1EcmIndividualReplica();

void DoCADes1Ecm(ARG arg_list);
void DoCA4FixedEcm(ARG arg_list);
void DoCA4Ecm2Keys(ARG arg_list);
void DoCA6DES(ARG arg_list);
void DoCAGetChipProperties(ARG arg_list);
void DoCASetControlWordClearCW(ARG arg_list);
void DoCASetControlWordEncryptedCW(ARG arg_list);
void DoCAXtvPip(ARG arg_list);
void DoCADesTest601(ARG arg_list);
void DoCADesTest602(ARG arg_list);
void DoCADesTest603(ARG arg_list);
void DoCADesTest604(ARG arg_list);
void DoCADesTest605(ARG arg_list);
void DoCADesTest611(ARG arg_list);
void DoCADesTest611_nsa(ARG arg_list);
void DoCADesTest611_syn(ARG arg_list);
void DoCADesTest616(ARG arg_list);
void DoCADesTest617(ARG arg_list);
void DoCADesTest627(ARG arg_list);
void DoCADesTest628(ARG arg_list);
void DoCADesTest601_nsa(ARG arg_list);
void DoCADesTest602_nsa(ARG arg_list);
void DoCADesTest603_nsa(ARG arg_list);
void DoCADesTest604_nsa(ARG arg_list);
/*
void DoCADesTest605_nsa(ARG arg_list);
*/
void DoCADesTest616_nsa(ARG arg_list);
void DoCADesTest627_nsa(ARG arg_list);
void DoCADesTest628_nsa(ARG arg_list);
void DoCADesTest601_syn(ARG arg_list);
void DoCADesTest602_syn(ARG arg_list);
void DoCADesTest603_syn(ARG arg_list);
void DoCADesTest604_syn(ARG arg_list);

void DoCADesTest616_syn(ARG arg_list);
void DoCADesTest627_syn(ARG arg_list);
void DoCADesTest628_syn(ARG arg_list);

void DoCADesTest629(ARG arg_list);
void DoCADesTest639(ARG arg_list);

#ifdef SVP_TEST 
void DoCADesTest801(ARG arg_list);
void DoCADesTest802(ARG arg_list);
void DoCADesTest803(ARG arg_list);
void DoCADesTest804(ARG arg_list);
void DoCADesTest805(ARG arg_list);
void DoCADesTest806(ARG arg_list);
void DoCADesTest807(ARG arg_list);
void DoCADesTest808(ARG arg_list);
void DoCADesTest901(ARG arg_list);

#endif


#ifdef BICM_BRCM_KEY_LADDER
CAHDI_BOOLEAN DoCACGetChipSecurityTest(CAHDI_BOOLEAN DumpFlag); 

CAHDI_BOOLEAN DoCACweTest701(CAHDI_BOOLEAN DumpFlag);
CAHDI_BOOLEAN DoCACweTest702();
/*
CAHDI_BOOLEAN DoCA2DesTest(NDS_BYTE CaValue,  NDS_BYTE *dscrKey, int dscrKeyLength, 
								NDS_BYTE descrambler_1, NDS_BYTE descrambler_2 );
*/
CAHDI_BOOLEAN DoCA2DesTest( NDS_BYTE *dscrKey, int dscrKeyLength, NDS_BYTE descrambler_1, NDS_BYTE descrambler_2 );
CAHDI_BOOLEAN DoCACweTest703();
CAHDI_BOOLEAN DoCACweTest704();
CAHDI_BOOLEAN DoCACweTest705();
CAHDI_BOOLEAN DoCACweTest706();
CAHDI_BOOLEAN DoCACweTest707();
CAHDI_BOOLEAN DoCACweTest708();
CAHDI_BOOLEAN DoCACweTest709();
CAHDI_BOOLEAN DoCACweTest710();
CAHDI_BOOLEAN DoCACweTest711();
CAHDI_BOOLEAN DoCACweTest712();
CAHDI_BOOLEAN DoCACweTest713();
CAHDI_BOOLEAN DoCACweTest714();
CAHDI_BOOLEAN DoCACweTest716();
CAHDI_BOOLEAN DoCACweTest717();
CAHDI_BOOLEAN DoCACweTest718();
CAHDI_BOOLEAN DoCACweTest753();
CAHDI_BOOLEAN DoCACweTest754();
CAHDI_BOOLEAN DoCACweTest755();
CAHDI_BOOLEAN DoCACweTest762();
CAHDI_BOOLEAN DoCACweTest763();
CAHDI_BOOLEAN DoCACweTest765();
CAHDI_BOOLEAN DoCACweTest766();
CAHDI_BOOLEAN DoCACweTest767();
CAHDI_BOOLEAN DoCACweTest768();
CAHDI_BOOLEAN DoCACweTest769();
CAHDI_BOOLEAN DoCACweTest782();
CAHDI_BOOLEAN DoCAEncryptData( NDS_BYTE *inp_params, unsigned int  params_len ,NDS_BYTE *inp_response);

CAHDI_BOOLEAN DoCACweTest703_02();
CAHDI_BOOLEAN DoCACweTest704_02();
CAHDI_BOOLEAN DoCACweTest705_02();
CAHDI_BOOLEAN DoCACweTest706_02();
CAHDI_BOOLEAN DoCACweTest707_02();
CAHDI_BOOLEAN DoCACweTest708_02();
CAHDI_BOOLEAN DoCACweTest709_02();
CAHDI_BOOLEAN DoCACweTest712_02();
CAHDI_BOOLEAN DoCACweTest720_02();
CAHDI_BOOLEAN DoCACweTest763_02();
CAHDI_BOOLEAN DoCACweTest702_nsa();
CAHDI_BOOLEAN DoCACweTest703_02_nsa();
CAHDI_BOOLEAN DoCACweTest704_02_nsa();
CAHDI_BOOLEAN DoCACweTest705_02_nsa();
CAHDI_BOOLEAN DoCACweTest706_02_nsa();
CAHDI_BOOLEAN DoCACweTest707_02_nsa();
CAHDI_BOOLEAN DoCACweTest708_02_nsa();
CAHDI_BOOLEAN DoCACweTest709_02_nsa();
CAHDI_BOOLEAN DoCACweTest712_02_nsa();
CAHDI_BOOLEAN DoCACweTest720_02_nsa();

CAHDI_BOOLEAN DoCACweTest703_10();
CAHDI_BOOLEAN DoCACweTest704_10();
CAHDI_BOOLEAN DoCACweTest705_10();
CAHDI_BOOLEAN DoCACweTest706_10();
CAHDI_BOOLEAN DoCACweTest707_10();
CAHDI_BOOLEAN DoCACweTest708_10();
CAHDI_BOOLEAN DoCACweTest712_10();
CAHDI_BOOLEAN DoCACweTest720_10();
CAHDI_BOOLEAN DoCACweTest763_10();

CAHDI_BOOLEAN DoCACweTest703_10_nsa();
CAHDI_BOOLEAN DoCACweTest704_10_nsa();
CAHDI_BOOLEAN DoCACweTest705_10_nsa();
CAHDI_BOOLEAN DoCACweTest706_10_nsa();
CAHDI_BOOLEAN DoCACweTest707_10_nsa();
CAHDI_BOOLEAN DoCACweTest708_10_nsa();
CAHDI_BOOLEAN DoCACweTest712_10_nsa();
CAHDI_BOOLEAN DoCACweTest720_10_nsa();

CAHDI_BOOLEAN DoCACweTest703_10_syn();
CAHDI_BOOLEAN DoCACweTest704_10_syn();
CAHDI_BOOLEAN DoCACweTest705_10_syn();
CAHDI_BOOLEAN DoCACweTest706_10_syn();
CAHDI_BOOLEAN DoCACweTest707_10_syn();
CAHDI_BOOLEAN DoCACweTest708_10_syn();
CAHDI_BOOLEAN DoCACweTest712_10_syn();
CAHDI_BOOLEAN DoCACweTest720_10_syn();



#endif	
		


void DoCADesTest(
   UBYTE CaValue,
   UBYTE descrambler_1,
   UBYTE descrambler_2
);

void DoCADesTest_nsa(
   UBYTE CaValue,
   UBYTE descrambler_1,
   UBYTE descrambler_2
);

void DoCADisableHighSpeedDataProcessing(ARG arg_list);


#endif /* CATEST_H */
