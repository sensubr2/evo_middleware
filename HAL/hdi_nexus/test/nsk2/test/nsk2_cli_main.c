/***************************************************************************
 *     Copyright (c) 2003, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: bicm_cli_main.c $
 * $brcm_Revision:$
 * $brcm_Date:$
 *
 * Module Description: This file contains Broadcom NDS ICAM client
 *                     test application menus.                     
 *
 * Revision History:
 *
 * $brcm_Log:$
 * 
 *
 ***************************************************************************/
#include <stdio.h>  
#include <stdlib.h>  
#include <string.h>      /* for memset */
#include "bcmtaskpriority.h"


#include "bstd.h"
#include "bkni.h"
#include "bkni_multi.h"
#include "nsk2hdi_usrlib.h"
#include "nsk2hdx_usrlib.h"
#include "nexus_nsk2hdx_init.h"
#include "nsk2hdi.h"
#include "nexus_nsk2hdx.h"
#include "harm_api.h"
#include "catest.h"
#include "nsk2_cli_util.h"
#include "nsk2_cli_main.h"
#include "nsk2hdi_test_func.h"
#include "nsk2hdi_test_liveplay.h" 
#include "nsk2hdi_test.h"

unsigned long gXConnection = 1000;
unsigned long gXConnection1 = 1001;
unsigned long gXConnection2= 1002;
unsigned long gXConnection3 = 1003;
unsigned long gXConnection4 = 1004;
unsigned long gXConnection5= 1005;
unsigned long gXConnection6 = 1006;
unsigned long gXConnection7 = 1007;


NDS_UBYTE  gHwModuleId = 0;



extern unsigned int emm_test_num;
extern int num_of_emms;


static void NSK2_CLI_CATest(
		int sc_id
);

static void NSK2_CLI_CATest1(
		void
);
static void NSK2_CLI_CATest2(
		unsigned long x_connection
);
static void NSK2_CLI_CATest3(
		void
);

static void BICM_CLI_CATest4(
		void 
);



static void NSK2_CLI_VerifierTest(void);
static void NSK2_CLI_RPCTest(void);

void SelectAlgorithm(void);

unsigned int BICM_unEmmTestNum = 0;
unsigned int BICM_unEmm660Count = 0;

/*#define BDBG_MSG(x) BKNI_Printf x */

BDBG_MODULE(BICM);

extern int Nsk2hdi_Test_601(void);
extern int Nsk2hdi_Test_616(void);
extern int Nsk2hdi_Test_627(void);

extern void HARM_CardInserted(NDS_ULONG screader_id);
extern void HARM_CardRemoved(NDS_ULONG screader_id);
extern BKNI_EventHandle				RcvSCSem ;;
extern void configFrontEnd(void);

extern unsigned int sc_id;
#if 0
extern NDS_STATUS32 NSK2HDX_CardInserted(NDS_ULONG screader_id);

extern NDS_STATUS32 NSK2HDX_CardRemoved(NDS_ULONG  screader_id);
#endif


int NSK2_CLI_TopMenu(
		void *data
) 
{
	NDS_STATUS errCode = NSK2HDX_OK;
	unsigned int command_id, usrSel;

    /* Initialize the tuner */
    configFrontEnd ();

#ifdef NSK2_RPC

printf("Start RPC now...\n");
NSK2_CLI_RPCTest();
#endif

	while(1) {
		BKNI_Printf("\nSelect ICAM test to Test:\n");
		BKNI_Printf("1) Check Smart Card communication(Test 0-99)\n");
		BKNI_Printf("2) Check EMM filtering(Test 2xx)\n");
		BKNI_Printf("3) Check ECM filtering(Test 4xx)\n");
		BKNI_Printf("4) Check DESCRAMBLER(Test 600-649)\n");
#ifdef BICM_BRCM_KEY_LADDER		
		BKNI_Printf("5) Check CWE(VGS Keyladder)(Test 7xx)\n");	

		BKNI_Printf("6) Check System Test(Test 660,801)\n");
    #if 0      
		BKNI_Printf("8) Pick XConnection, Icam Band, Input Band, and Parser Band\n");		
	#endif
#endif
		BKNI_Printf("9) Real InitVerifier( Test 650)\n");     
		BKNI_Printf("a) RPC test\n");  
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */


				return 0;				

			case 1:
				NSK2_CLI_CATest(sc_id);
				break;

				
			
			case 2:

				NSK2_CLI_CATest1();

				break;

			case 3:
				NSK2_CLI_CATest2(0);
				break;
		
			case 4:
				NSK2_CLI_CATest3();
				break;
		#if 0			
#ifdef BICM_BRCM_KEY_LADDER		
			case 5:
				BICM_CLI_CATest6();
				break;
#endif				
				
			case 6:
				BICM_CLI_CATest4(inoutp_moduleHandle);
				break;
				
			case 7:
				SelectAlgorithm();
				break;									
#endif
			case 8:
/*
				NSK2_CLI_StartXConnection(&openXConnectionreq);
*/
				
				break;	



			case 9:
				NSK2_CLI_VerifierTest();
			
				break;



			case 10:
				NSK2_CLI_RPCTest();
				break;		
#if 0	

			case 11:
				InitVerifier3(3, 4, &pVersion);
				break;	
				
			case 12:
				InitVerifier4(3, 4, &pVersion);
				break;
#endif

#if 0 /*def BICM_BRCM_KEY_LADDER */	
#ifdef BICM_INTERAL_KEYLADDER_TEST
			case 13:
				BICM_CLI_CATest5();
				break;
				
			case 14:
				/* 11/07/06,AllenC. only for VGS and ICAM mode switch, need create function in bicm.c  to check current setting*/
				if (inoutp_moduleHandle->moduleHandle->currentSettings.bIsVGS == false) {
					inoutp_moduleHandle->moduleHandle->currentSettings.bIsVGS = true;
					BICM_SetSystem( inoutp_moduleHandle->moduleHandle, true);
					BKNI_Printf("Change from ICAM2 to VGS\n");
				}
				else {
					inoutp_moduleHandle->moduleHandle->currentSettings.bIsVGS = false;
					BICM_SetSystem( inoutp_moduleHandle->moduleHandle,	false);					
					BKNI_Printf("Change from VGS to ICAM2\n");					
				}
				break;				
#endif				
#endif				

			case 15:
			
				break;
				
			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}

BICM_P_DONE_LABEL:	     
/*
	BICM_CLI_CloseModule(inoutp_moduleHandle->moduleHandle);	
*/
	BDBG_LEAVE(NSk2_CLI_TopMenu);
	
	if (errCode == NSK2HDX_OK)
		return 0;	
	else
		return -1;


}

int NSK2_CLI_main(
		void *data
)
{
	

	BSTD_UNUSED(data);

	NSK2_CLI_TopMenu(data);
	return 0;

}



static void NSK2_CLI_CATest(
		int screader
)
{
	char    choicebuf[10];
	static unsigned int sc_id; 
	memset(choicebuf, 0, sizeof(choicebuf));

	sc_id = screader;
	
	while(1) {
		BKNI_Printf("\nSelect CA Test to Test:\n");
		BKNI_Printf("1) DoSC1 (test  1-11, 38k test) \n");
		BKNI_Printf("2) DoSC2 (test 14-20, flow control test) \n");
		BKNI_Printf("3) DoSC3 (test 21-26, 9k test) \n");
		BKNI_Printf("4) DoSC4 (test 33-38, 19k test) \n");
		BKNI_Printf("5) DoSC5 (test 42-47, 76k test) \n");
		BKNI_Printf("6) DoSC6 (test 50-55, 153k test) \n");
		BKNI_Printf("7) DoSC9 (test 60-66, special command test) \n");
		BKNI_Printf("a) DoSC1 1 by 1 (test  1-11, 38k  card) \n");
		BKNI_Printf("b) DoSC2 1 by 1 (test 14-20, flow control test) \n");	
		BKNI_Printf("c) DoSC3 1 by 1 (test 21-26, 9k test) \n");
		BKNI_Printf("d) DoSC4 1 by 1 (test 33-38, 19k test) \n");
		BKNI_Printf("e) DoSC4 1 by 1 (test 42-47, 76k test) \n");
		BKNI_Printf("f) DoSC5 1 by 1 (test 50-55, 153k test) \n");
		BKNI_Printf("g) DoSC6 1 by 1 (test 60-66, special command test) \n");
		BKNI_Printf("h) DoSC7 1 by 1 (test 80-85, frequencies, 3V/5V, insert/removal test) \n");
		BKNI_Printf("i) DoSC9 1 by 1 (test 86-89, C4/C8 test) \n");
	
		BKNI_Printf("0) Exit\n");

		memset(choicebuf, 0, sizeof(choicebuf));
		Prompt1(choicebuf);
		BKNI_Printf("%s\n",choicebuf);		

		switch (choicebuf[0])  {
			case '0':  /* Exit */
				return;

			case '1':
				/*
				1)  Scr3.38k 
				-----
				a. insert smart card : "Scr3.38k"
				b. Active the test procedure SC1. (tests 1- 11)
				*/
				DoSC1(sc_id);
				break;		

			case '2':
				/*
				1)  check flow control for Scr3.fc 
				-----
				a. insert smart card : "Scr3.fc"
				b. Active the test procedure SC9. (tests 15- 17)
				*/
				DoSC2(sc_id);
				break;

			case '3':
				/*
				2)  9600 
				-----
				a. insert smart card : "Scr3.9k"
				b. Active the test procedure SC2. (tests 21- 26)
				*/
				DoSC3(sc_id);
				break;

			case '4':
				/*
				3)  19200 
				------
				a. insert smart card : "Scr3.19k"
				b. Active the test procedure SC3.  (tests 37- 42)
				*/
				DoSC4(sc_id);
				break;

			case '5':
				/*
				3)  76K 
				------
				a. insert smart card : "Scr3.76k"
				b. Active the test procedure SC3.  (tests 37- 42)
				*/
				DoSC5(sc_id);
				break;

			case '6':
				/*
				3)  153K 
				------
				a. insert smart card : "Scr3.153k"
				b. Active the test procedure SC3.  (tests 37- 42)
				*/
				DoSC6(sc_id);
				break;

			case '7':
				/*
				8) special commands
				----------------
				a. insert smart card : "scr3.38k"
				b. Active the test procedure SC8. (tests 87- 91)
				*/
				DoSC9(sc_id);
				break;
				

			case 'a':
				/*
				a)  Scr3.38k 
				-----
				a. insert smart card : "Scr3.38kt"
				b. Run tests 1-11 individualy.
				*/
				DoSC1Individual(sc_id);
				break;

			case 'b':
				/*
				b)  Scr3.fc
				-----
				a. insert smart card : "Scr3.fc"
				b. Run tests 15-17 individually.
				*/
				DoSC2Individual(sc_id);
				break;

			case 'c':
				/*
				b)  9600 
				-----
				a. insert smart card : "Scr3.9k"
				b. Run tests 21-26 individually.
				*/
				DoSC3Individual(sc_id);
				break;

			case 'd':
				/*
				c)  19200 
				------
				a. insert smart card : "Scr3.19k"
				b. Run tests 33- 38 individually.
				*/
				DoSC4Individual(sc_id);
				break;

			case 'e':
				/*
				c)  76K 
				------
				a. insert smart card : "Scr3.76k"
				b. Run tests 42-47 individually.
				*/
				DoSC5Individual(sc_id);
				break;

			case 'f':
				/*
				c)  153k 
				------
				a. insert smart card : "Scr3.153k"
				b. Run tests 50- 55 individually.
				*/
				DoSC6Individual(sc_id);
				break;


			case 'g':
				/*
				d)  6.75Mhz ,13.5Mhz
				--------
				a. insert smart card : "Scr3.ta1-32 or Scr3.ta1-52"
				b. Run tests 60- 61 individually.
				*/
				DoSC7Individual(sc_id);
				break;

			case 'h':
				/*
				e) stability,check flow control,check guard time
				---------
				a. insert smart card : "Scr3.38k"
				b. Run tests 72- 76 individually.
				*/
				DoSC8Individual(sc_id);
				break;

			case 'i':
				/*
				h) special commands
				----------------
				a. insert smart card : "iotest"
				b. Run tests 87- 91 individually.
				*/
				DoSC9Individual(sc_id);
				break;
				
			case 'j':
/*				DoSCActivateC4(sc_id);*/
				printf("Check later\n"); 
				break;

			case 'k':
				/*DoSCActivateC8(sc_id);*/
				printf("Check later\n"); 
				break;			
		
											
		
			case 'z':
				/*
				z) Reset any NDS T=0 card and receive ATR data
				----------------
				a. insert any T=0 smart card.
				*/
			/*	DoT0SCReset(sc_id);*/
				printf("Check later\n"); 
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, choicebuf = %c\n\n", *choicebuf);				
				break;
			}

		}
}


static void NSK2_CLI_CATest1()
{
	unsigned int command_id;
	XCON_SETTINGS settings;

#if 0	
	settings.vidoe_pid = 0x200;
	settings.audio_pid = 0x280;
	settings.pcr_pid = 0x1FFE;
	settings.parser_band = 0;
	settings.ecm_conn = 0;
	NSK2HARM_OpenXConnection(&gXConnection, settings);
#else
    NDS_UBYTE  desc[] = {NSK2HDI_TEST_SOURCE_DESC_TAG, 1, NSK2HDI_TEST_DEFAULT_SOURCE};
	NSK2HDI_STATUS status ;
		
    status =  NSK2HDI_Test_AllocateXConnection(0, sizeof(desc), desc, &gXConnection); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
		   }

    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x1ffe, NSK2HDI_TEST_PCR_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
	}
		   
    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x200, NSK2HDI_TEST_VIDEO_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
			  }

    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x280, NSK2HDI_TEST_AUDIO_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
			   }
		   
#endif

	while(1) {
		BKNI_Printf("\nSelect ICAM test to Test:\n");
		BKNI_Printf("1) DoCAEmm1     play NSK2_Emm_filter01.ts    (test 201 - 214) \n");
		BKNI_Printf("2) DoCAEmm2     play NSK2_Emm_filter01.ts    (test 221 - 240) \n");	
		BKNI_Printf("3) DoCAEmm3     play NSK2_Emm_filter01.ts    (test 251 - 263) \n");	
		BKNI_Printf("6) DoCAEmm1     1 by 1  play NSK2_Emm_filter01.ts    (test 201 - 214) \n");
		BKNI_Printf("7) DoCAEmm2   1 by 1  play NSK2_Emm_filter01.ts  (test 221 - 240) \n");
		BKNI_Printf("8) DoCAEmm3   1 by 1  play NSK2_Emm_filter01.ts   (test 251-263)\n");

			
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();
		
		switch (command_id) {
			case 0:  /* Exit */
#if 0
				NSK2HARM_CloseXConnection(gXConnection);
#else
				 
				NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection, 0x200);
				NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection, 0x280);
				NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection, 0x1FFE);
				NSK2HDI_Test_DeallocateXConnection(gXConnection); 
#endif
				return;


			case 1:
				/*
				1) 5EMM stream
				------------
				a. Active the test procedure 5EMM.  (tests 201 - 210)
				b. At the same time run the stream repeatly .
				*/
				DoCAEmm1(NULL);
				break;


			case 2:
				/*
				2) EMMTID stream
				------------
				a. Active the test procedure EMMTID. (tests 221 - 240)
				b. At the same time run the stream repeatly .
				*/

				DoCAEmm2(NULL);
				break;

			case 3:
				/*
				3)  EMMNDS Stream 
				---------------
				a. Active the test procedure EMMNDS  (test 251)
				b. At the same time run the stream just ONCE .
				*/

				DoCAEmm3(NULL);
				break;
#if 0

			case 4:
				/*
				4) 12Emm stream
				------------
				a. Active the test procedure 12EMM. (tests 262 - 263)
				b. At the same time run the stream repeatly .
				*/

				DoCA12Emm(NULL);
				break;

			case 5:
				/*
				5)  BURSTEMM Stream 
				---------------
				a. Active the test procedure BURSTEMM. (test 274)
				b. At the same time run the stream just ONCE .
				*/

				DoCABurstEmm(NULL);
				break;
	#endif			
			case 6:
				/*
				6) 5EMM stream
				------------ 
				a. Active the test procedure 5EMM.  (tests 201 - 210)
				b. At the same time run the stream repeatly .
				*/
				DoCA5EmmIndividual();   
				break;

			case 7:
				/*
				7) EMMTID stream
				------------
				a. Active the test procedure EMMTID. (tests 221 - 240)
				b. At the same time run the stream repeatly .
				*/

				DoCAEmmTidIndividual();
				break;


			case 8:
				/*
				8)  EMMNDS Stream
				---------------
				a. Active the test procedure EMMNDS  (test 251)
				b. At the same time run the stream just ONCE .
				*/

				DoCAEmmNDSIndividual();
				break;
#if 0

			case 9:
				/*
				9) 12Emm stream
				------------
				a. Active the test procedure 12EMM. (tests 262 - 263)
				b. At the same time run the stream repeatly .
				*/

				DoCA12EmmIndividual();
				break;

			case 10:
				/*
				a)  BURSTEMM Stream
				---------------
				a. Active the test procedure BURSTEMM. (test 274)
				b. At the same time run the stream just ONCE .
				*/

				DoCABurstEmmIndividual();
				break;
		
			case 11:
				BKNI_Printf( "Disable All filter associated to gXConnection = %d\n", gXConnection);
   				BICM_CLI_DisableAllFilter(gXConnection); 
				break;

			case 12:
				BKNI_Printf( "Disable All filter associated to gXConnection1 = %d\n", gXConnection1);
				BICM_CLI_DisableAllFilter(gXConnection1); 
				break;

			case 13:
				BKNI_Printf( "Disable All filter associated to gXConnection2 = %d\n", gXConnection2);
				BICM_CLI_DisableAllFilter(gXConnection2); 				
				break;				
				
			case 14:
				DoCAEmmLongEMM(NULL); 				
				break;

			case 15:
				DoFakeCAEmmTest660(NULL);
				break;
#endif	
			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}	
		
	}

}



static void NSK2_CLI_CATest2(unsigned long x_connection)
{
	unsigned int command_id;	
	XCON_SETTINGS settings;

    NDS_UBYTE  desc[] = {NSK2HDI_TEST_SOURCE_DESC_TAG, 1, NSK2HDI_TEST_DEFAULT_SOURCE};
	NSK2HDI_STATUS status ;

    status =  NSK2HDI_Test_AllocateXConnection(0, sizeof(desc), desc, &gXConnection); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
		   }

    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x1ffe, NSK2HDI_TEST_PCR_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
	}
		   
    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x200, NSK2HDI_TEST_VIDEO_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
			  }

    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x280, NSK2HDI_TEST_AUDIO_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
			   }

    status =  NSK2HDI_Test_AllocateXConnection(0, sizeof(desc), desc, &gXConnection1); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
		   }

    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection1, 0x1ffe, NSK2HDI_TEST_PCR_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
	}
		   
    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection1, 0x200, NSK2HDI_TEST_VIDEO_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
			  }

    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection1, 0x280, NSK2HDI_TEST_AUDIO_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
			   }
    
	/*
	Checking ECM filtering : 
	=======================
	*/


	while(1) {
		BKNI_Printf("\nSelect ICAM test to Test:\n");
		BKNI_Printf("1) DoCAEcm1     (tests 401 - 415) \n");
		BKNI_Printf("2) DoCAEcm2     (tests 420-460) \n");
		BKNI_Printf("3) DoCAEcm3     (tests 483-486) \n");
		BKNI_Printf("7) DoCAEcm1 1 by 1    (tests 401 - 415) \n");
		BKNI_Printf("8) DoCAEcm2 1 by 1   (tests420-460) \n");
		BKNI_Printf("9) DoCAEcm3 1 by 1    (tests 483 - 486) \n");
			
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();
	
		switch (command_id) {
			case 0:  /* Exit */
				NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection, 0x200);
				NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection, 0x280);
				NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection, 0x1FFE);
				NSK2HDI_Test_DeallocateXConnection(gXConnection); 

				NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection1, 0x200);
				NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection1, 0x280);
				NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection1, 0x1FFE);
				NSK2HDI_Test_DeallocateXConnection(gXConnection1); 
				return;

#if 0
			case 1:
				/*
				1) SCR-2 stream
				------------
				a. Active the test procedure SCR-2.  (tests 401 - 419)
				b. At the same time run the stream repeatly .
				*/

/*				DoCAEcmSCR2(NULL);
*/
				settings.vidoe_pid = 0x200;
				settings.audio_pid = 0x280;
				settings.pcr_pid = 0x1FFE;
				settings.parser_band = 0;
			
				NSK2HARM_OpenXConnection(&gXConnection, settings);

				DoCAEcm1(NULL);
				NSK2HARM_CloseXConnection(gXConnection);
				break;
			
			case 2:
				/*
				1) SCR-2 stream
				------------
				a. Active the test procedure SCR-2.  (tests 401 - 419)
				b. At the same time run the stream repeatly .
				*/
				settings.vidoe_pid = 0x200;
				settings.audio_pid = 0x280;
				settings.pcr_pid = 0x1FFE;
				settings.parser_band = 0;
			
				NSK2HARM_OpenXConnection(&gXConnection, settings);
				settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
			
			
				NSK2HARM_OpenXConnection(&gXConnection1, settings);

				DoCAEcm2(NULL);
				NSK2HARM_CloseXConnection(gXConnection);
				NSK2HARM_CloseXConnection(gXConnection1);
				break;

			case 3:
			
				settings.vidoe_pid = 0x200;
				settings.audio_pid = 0x280;
				settings.pcr_pid = 0x1FFE;
				settings.parser_band = 0;
				settings.ecm_conn = 0;
				NSK2HARM_OpenXConnection(&gXConnection, settings);
				settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
			
				NSK2HARM_OpenXConnection(&gXConnection1, settings);
						settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
				
				NSK2HARM_OpenXConnection(&gXConnection2, settings);
				settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
				
				NSK2HARM_OpenXConnection(&gXConnection3, settings);
						settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
				
				NSK2HARM_OpenXConnection(&gXConnection4, settings);
				settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
				
				NSK2HARM_OpenXConnection(&gXConnection5, settings);

				DoCAEcm3(NULL);
				NSK2HARM_CloseXConnection(gXConnection);
				NSK2HARM_CloseXConnection(gXConnection1);
				NSK2HARM_CloseXConnection(gXConnection2);
				NSK2HARM_CloseXConnection(gXConnection3);
				NSK2HARM_CloseXConnection(gXConnection4);
				NSK2HARM_CloseXConnection(gXConnection5);
				break;

			case 7:
				/*
				3) SCR-2 stream
				------------
				a. Active the test procedure SCR-2.  (tests 401 - 419)
				b. At the same time run the stream repeatly .
				*/
					settings.vidoe_pid = 0x200;
						settings.audio_pid = 0x280;
						settings.pcr_pid = 0x1FFE;
						settings.parser_band = 0;
						settings.ecm_conn = 0;
						NSK2HARM_OpenXConnection(&gXConnection, settings);

				DoCAEcmSCR2Individual(gXConnection);
				NSK2HARM_CloseXConnection(gXConnection);
				break;

			case 8:
				/*
				3) SCR-2 stream
				------------
				a. Active the test procedure SCR-2.  (tests 401 - 419)
				b. At the same time run the stream repeatly .
				*/
				settings.vidoe_pid = 0x200;
				settings.audio_pid = 0x280;
				settings.pcr_pid = 0x1FFE;
				settings.ecm_conn = 0;
				NSK2HARM_OpenXConnection(&gXConnection, settings);
				settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
			
				NSK2HARM_OpenXConnection(&gXConnection1, settings);

				DoCAScr2XtvIndividual();
				NSK2HARM_CloseXConnection(gXConnection);
				NSK2HARM_CloseXConnection(gXConnection1);
				break;

			case 9:
	
				settings.vidoe_pid = 0x200;
				settings.audio_pid = 0x280;
				settings.pcr_pid = 0x1FFE;
				settings.parser_band = 0;
				settings.ecm_conn = 0;
				NSK2HARM_OpenXConnection(&gXConnection, settings);
				settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
			
				NSK2HARM_OpenXConnection(&gXConnection1, settings);
						settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
			
				NSK2HARM_OpenXConnection(&gXConnection2, settings);
				settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
			
				NSK2HARM_OpenXConnection(&gXConnection3, settings);
						settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
			
				NSK2HARM_OpenXConnection(&gXConnection4, settings);
				settings.vidoe_pid = 0;
				settings.audio_pid = 0;
				settings.pcr_pid = 0;
				
				NSK2HARM_OpenXConnection(&gXConnection5, settings);

				DoCAEmmEcmIndividual(NULL);
				NSK2HARM_CloseXConnection(gXConnection);
				NSK2HARM_CloseXConnection(gXConnection1);
				NSK2HARM_CloseXConnection(gXConnection2);
				NSK2HARM_CloseXConnection(gXConnection3);
				NSK2HARM_CloseXConnection(gXConnection4);
				NSK2HARM_CloseXConnection(gXConnection5);
				break;
#else
            case 7:
                DoCAEcmSCR2Individual(0);
                break;
                
            case 8:
				DoCAScr2XtvIndividual();
                break;
#endif				

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
		
	}

}



static void NSK2_CLI_CATest3()
{
	unsigned int command_id;	

	

	while(1) {
		BKNI_Printf("\nSelect single NSK2 test to Test:\n");
		BKNI_Printf("1) test 601 \n");
		BKNI_Printf("2) test 616      \n");
		BKNI_Printf("3) test 627 \n");
		BKNI_Printf("4) test 607 \n");
		BKNI_Printf("5) test 608      \n");
		BKNI_Printf("6) test 609      \n");
	BKNI_Printf("7) test 606      \n");
		BKNI_Printf("8) M2M test 801  \n");
		BKNI_Printf("9) SHA1 BL test 770 \n");
/*		
		BKNI_Printf("9) M2M test 850 AES-ECB-CLR \n");
*/		
		BKNI_Printf("a) M2M test 858 (4 bytes) \n");
		BKNI_Printf("b) M2M test 859 (16 bytes)\n");
		BKNI_Printf("c) M2M test 860 (17 bytes) \n");
/*		
		BKNI_Printf("d) M2M test 854 RC4  \n");
		BKNI_Printf("e) M2M test 855 TDES SCTE52 \n");
*/		
		BKNI_Printf("d) M2M test 861 (23 bytes) \n");
		BKNI_Printf("e) M2M test 862 (513 bytes) \n");
		BKNI_Printf("f) Get OTP Properties 701  \n");
	
/*
	#ifdef SYN_AES_TEST
	BKNI_Printf("e) Do Synamedia AES test , play 1ECM_AES_scrambled\n");
        #endif
*/        
#if defined(BICM_BRCM_KEY_LADDER)		
		BKNI_Printf("e) Do XHDICA_SetControlWordClear CW test , play 1ECM\n");	
		BKNI_Printf("f) Do XHDICA_SetControlWord Encrypted CW test, play 1ECM \n");			
#endif		
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();
	
		switch (command_id) {
			case 0:  /* Exit */
				return;

			case 1:
				/*
				1) 1ECM stream
				------------
				a. Active the test procedure 1ECMDES. (tests 601-605)
				b. At the same time run the stream stream repeatly .
				*/
	/* Filter ECM */
		
				Nsk2hdi_Test_601();

				break;


			case 2:
				/*
				2) 4FixedEcm stream
				----------------
				a. Active the test procedure 4FIXEDECM.  (test 616)
				b. At the same time run the stream repeatly .
				*/
					Nsk2hdi_Test_616();

				break;


			case 3:
				/*
				3) 4ECM2KEYS stream
				----------------
				a. Active the test procedure 4ECM2KEYS.  (tests 627-628)
				b. At the same time run the stream just once.
				*/

				Nsk2hdi_Test_627();
				break;


			case 4:
				/*
				3) 4ECM2KEYS stream
				----------------
				a. Active the test procedure 4ECM2KEYS.  (tests 627-628)
				b. At the same time run the stream just once.
				*/

				
				Nsk2hdi_Test_607();
				break;
			case 5:


				Nsk2hdi_Test_608();
				break;
			case 6:
				/*
				5) 6DES stream
				----------------
				a. Active the test procedure 6DES.  (tests 639)
				b. At the same time run the stream repeatly.
				*/

				Nsk2hdi_Test_609();
				break;
			case 7:


				Nsk2hdi_Test_606();
				break;

			case 8:
				Nsk2hdi_Test_801();
				break;


			case 9:
				Nsk2hdi_Test_770();
				break;


			case 10:
				Nsk2hdi_Test_858();
				break;


			case 11:
				Nsk2hdi_Test_859();
				break;

			case 12:
				Nsk2hdi_Test_860();
				break;

			case 13:
/*				Nsk2hdi_Test_854(); */
				Nsk2hdi_Test_861(); 
				break;

			case 14:
				Nsk2hdi_Test_862();
				break;


			case 15:
				Nsk2hdi_Test_701();
				break;


		}
		
	}


}

#define NUM_EMM_BUFFERS 10
#define NUM_ECM_BUFFERS 10

static void NSK2_CLI_VerifierTest(void){
#ifdef VERIFIER_TEST
	  unsigned long *pVersion;
#endif
	XCON_SETTINGS settings;
#if 0
	gDevice.Nsk2Hdi_handle = NEXUS_Nsk2hdiModule_Init(NULL);
	if ( !gDevice.Nsk2Hdi_handle )
	{
		printf("Unable to init Nsk2hdi");
		return -1;
	}
	

	/*
	NSK2HDI_CaMasterDevice_Init();
*/
#endif

	#if 1

	

	
#if 0
	settings.vidoe_pid = 0x200;
	settings.audio_pid = 0x280;
	settings.pcr_pid = 0x1FFE;
	
	settings.parser_band = 0;
	settings.ecm_conn = 0;
	NSK2HARM_OpenXConnection(&gXConnection, settings);
#else
	NDS_UBYTE  desc[] = {NSK2HDI_TEST_SOURCE_DESC_TAG, 1, NSK2HDI_TEST_DEFAULT_SOURCE};
	NSK2HDI_STATUS status ;

	status =  NSK2HDI_Test_AllocateXConnection(0, sizeof(desc), desc, &gXConnection); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
	}

	status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x1ffe, NSK2HDI_TEST_PCR_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
	}

	status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x200, NSK2HDI_TEST_VIDEO_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
	}

	status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x280, NSK2HDI_TEST_AUDIO_STREAM_TYPE); 
	if (status ) {
		BDBG_ERR(("At line %d of %s status = %d \n", __LINE__,__FILE__,status)); 
	}
#endif

  
  /***************************************************************************************
	  Config CA descrambler 
  ***************************************************************************************/

	  /* Call NDS ICAM Init */
#ifdef VERIFIER_TEST
		NSK2HDX_SetScreaderHwInfo(&sc_id, 1);	
		
	   NSK2HDX_SetEmmHwInfo(NUM_EMM_BUFFERS);
		NSK2HDX_SetEcmHwInfo(NUM_ECM_BUFFERS);

	   InitVerifier(3, 4, &pVersion); 

#endif

#ifdef NSK2_RPC
		NSK2HARM_InitVerifier();

#endif

BKNI_Sleep(1000);
	/*	InitVerifier(3, 4, &pVersion);
	  */
#endif



	  printf("Press ENTER to stop decode\n");
	  getchar();
  getchar();
	  /* example shutdown */
	  /***************************************************************************************
		  Remove CA descrambler 
	  ***************************************************************************************/

}


static void NSK2_CLI_RPCTest(void){
#ifdef NSK2_RPC
	  unsigned long *pVersion;

	XConnSettings_t XConnSettings;
	  XConnection_t *hXConn ; 
	  NSK2HDI_TEST_LivePlay_t *inHandle ; /*= hXConn->ioChHandle;*/
	  LivePlaySettings livePlaySettings;
#if 0
 	NSK2_OpenXConnection_req_t openXConnectionreq;
	gDevice.Nsk2Hdi_handle = NEXUS_Nsk2hdiModule_Init(NULL);
	if ( !gDevice.Nsk2Hdi_handle )
	{
		printf("Unable to init Nsk2hdi");
		return -1;
	}
	

	/*
	NSK2HDI_CaMasterDevice_Init();
*/
#endif


#if 1

    int Error=0;

	XRemoteMsg_Init(1) ;
    Error = XRPC_Init();
    if (Error != NSK2HDX_OK)
    {
      BDBG_ERR(("NDS_RPC: XRPC_Init FAILURE: %d\n", (int) Error));
    }

    XRPC_MODULES_Init();
/*	
	NSK2_CLI_NSKHDX_Init(); 
*/
	NSK2HDX_SetScreaderHwInfo(&sc_id, 1);	

	printf("init done\n");
while(1){
	BKNI_Sleep(1000);
}
#endif
	


	  printf("Press ENTER to stop decode\n");
	  getchar();
  getchar();
	  /* example shutdown */
	  /***************************************************************************************
		  Remove CA descrambler 
	  ***************************************************************************************/
#endif
}





