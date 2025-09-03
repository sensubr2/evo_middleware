#include <stdio.h>
#include "bstd.h"
#include "bkni.h"

#include "highhdi121.h"
#include "nsk2hdi_test_func.h"

#define DWORD unsigned long
/*
#define DebugPrint printf
#define Sleep BKNI_Sleep
*/
#define FALSE false
#define TRUE true
#define DebugPrint printf
#define Sleep BKNI_Sleep
#define BKNI_INFINITE -1
static NDS_UBYTE prn_buf[256];

#define ECM_LENGTH 204
extern NSK2HDI_TEST_Device_t gDevice;

typedef struct {
	unsigned short	ecm_pid;
	unsigned char	ecm_polarity;
	unsigned char	ecm_buf_ptr[256];
	NDS_ULONG	x_connection;
} MY_ECM_MSG;

typedef struct {
	    int ecm_filter;
	    int even;
		int odd;
} ECM_FILTER_DATA;

typedef struct {

	ECM_FILTER_DATA EcmFilterData[6];

} XCONN_ECM_DATA;

static char		Tmp[256];
int				num_of_ecms, ecm_test_num;
int				EcmCount=0, MaxEcm=0, Waiting4ECM = FALSE;

MY_ECM_MSG		ecm_msg[1000];
unsigned long ECMBufPointer[200];
unsigned long ECMPolarity[200];

unsigned char	*EcmBuff0, *EcmBuff1;

extern NDS_ULONG gXConnection;
extern NDS_ULONG gXConnection1;
extern NDS_ULONG gXConnection2;
extern NDS_ULONG gXConnection3;
extern NDS_ULONG gXConnection4;
extern NDS_ULONG gXConnection5;
extern NDS_ULONG gXConnection6;

#define ECM_TEST_1_PID      0x500
#define ECM_TEST_2_PID      0x501
#define ECM_TEST_3_PID      0x502
#define ECM_TEST_4_PID      0x503
#define ECM_TEST_5_PID      0x504
#define ECM_TEST_6_PID      0x505
#define ECM_TEST_7_PID      0x506
#define ECM_TEST_8_PID      0x507
#define ECM_TEST_9_PID      0x510
#define ECM_TEST_10_PID     0x511
#define ECM_TEST_1FFE_PID   0x1FFE

typedef struct{
	NDS_ULONG x_connection;
	NDS_USHORT ecm_pid;
	NDS_UBYTE *ecm_buf;
	NDS_UBYTE polarity;
} ECM_ARRIVED_DATA;

extern unsigned int ca_test_num;
NDS_BYTE	control_data_V1[]	= { 
	0x01,
	0x08,
	0xBE,0xF9,0xB0,0x67,0x13,0xB8,0xBC,0x87
};

NDS_BYTE	control_data_V2[]	= { 
	0x01,
	0x08,
	0xBC,0xFB,0xB2,0x69,0x13,0xBA,0xBE,0x8B
};

NDS_BYTE	control_data_A1[]	= { 
	0x01,
	0x08,
	0xD3,0x94,0xDD,0x44,0x13,0xD5,0xD1,0xB9
};

NDS_BYTE	control_data_A2[]	= { 
	0x01,
	0x08,
	0xD6,0x91,0xD8,0x3F,0x13,0xD0,0xD4,0xB7
};


NDS_UBYTE	ControlWord_1[] = {0x01, 0x08, 0x2f, 0x61, 0x2d, 0xbd,0x08, 0x29, 0x2d, 0x5e};
  NDS_UBYTE   ControlWord_2[] = {0x01, 0x08,  0x2e, 0x60, 0x2c, 0xba,0x08, 0x28, 0x2c, 0x5c};
  NDS_UBYTE   ControlWord_3[] = { 0x01, 0x08, 0x2d, 0x63, 0x2f, 0xbf,0x08, 0x2b, 0x2f, 0x62};
  NDS_UBYTE   ControlWord_4[] = { 0x01, 0x08, 0x2c, 0x62, 0x2e, 0xbc,0x08, 0x2a, 0x2e, 0x60};

static unsigned char LongECM[][180] = {
    
    {
        0x00,0x00,0x01,0x42,0x7e,0x01,0x00,0x00,0xff,0xff,0x37,0x1e,0xc0,0x10,0x36,0x01,
            0x1e,0x07,0xfd,0x00,0x00,0x54,0x68,0x69,0x73,0x20,0x69,0x73,0x20,0x61,0x20,0x6d,
            0x61,0x78,0x69,0x6d,0x75,0x6d,0x20,0x6c,0x65,0x6e,0x67,0x74,0x68,0x20,0x45,0x43,
            0x4d,0x21,0x20,0x61,0x62,0x63,0x64,0x65,0x66,0x20,0x6c,0x65,0x6e,0x67,0x74,0x68,
            0x20,0x3d,0x20,0x62,0x34,0x53,0x6d,0x09,0x00,0x00,0x00,0x01,0x7e,0x01,0x00,0x00,
            0x22,0x02,0x00,0x00,0x03,0x00,0x02,0x00,0x4d,0x0b,0x00,0x11,0x48,0x01,0x00,0x00,
            0x00,0x00,0x00,0x11,0x00,0x4d,0x0b,0x00,0x12,0x48,0x01,0x00,0x00,0x00,0x00,0x00,
            0x12,0x00,0x4d,0x0b,0x00,0x13,0x48,0x01,0x00,0x02,0x00,0x00,0x00,0x13,0x00,0x4d,
            0x0b,0x00,0x14,0x48,0x01,0x00,0x01,0x00,0x00,0x00,0x14,0x00,0x4d,0x0b,0x00,0x16,
            0x48,0x01,0x00,0x04,0x00,0x00,0x00,0x16,0x00,0x4d,0x0b,0x00,0x15,0x48,0x01,0x00,
            0x00,0x00,0x00,0x00,0x15,0x00,0x03,0x27,0x0f,0x00,0x67,0x08,0x20,0x41,0x43,0x0d,
            0x33,0x33,0x37,0x1d
    },
    {
            0x00,0x00,0x01,0x42,0x7e,0x01,0x00,0x00,0xff,0xff,0x37,0x1e,0xc0,0x10,0x36,0x01,
                0x1e,0x07,0xfd,0x00,0x00,0x54,0x68,0x69,0x73,0x20,0x69,0x73,0x20,0x61,0x20,0x6d,
                0x61,0x78,0x69,0x6d,0x75,0x6d,0x20,0x6c,0x65,0x6e,0x67,0x74,0x68,0x20,0x45,0x43,
                0x4d,0x21,0x20,0x61,0x62,0x63,0x64,0x65,0x66,0x20,0x6c,0x65,0x6e,0x67,0x74,0x68,
                0x20,0x3d,0x20,0x62,0x34,0x53,0x6d,0x09,0x00,0x00,0x00,0x01,0x7e,0x01,0x00,0x00,
                0x22,0x02,0x00,0x00,0x03,0x00,0x02,0x00,0x4d,0x0b,0x00,0x11,0x48,0x01,0x00,0x00,
                0x00,0x00,0x00,0x11,0x00,0x4d,0x0b,0x00,0x12,0x48,0x01,0x00,0x00,0x00,0x00,0x00,
                0x12,0x00,0x4d,0x0b,0x00,0x13,0x48,0x01,0x00,0x02,0x00,0x00,0x00,0x13,0x00,0x4d,
                0x0b,0x00,0x14,0x48,0x01,0x00,0x01,0x00,0x00,0x00,0x14,0x00,0x4d,0x0b,0x00,0x16,
                0x48,0x01,0x00,0x04,0x00,0x00,0x00,0x16,0x00,0x4d,0x0b,0x00,0x15,0x48,0x01,0x00,
                0x00,0x00,0x00,0x00,0x15,0x00,0x03,0x27,0x0f,0x00,0x67,0x08,0x20,0x41,0x43,0x0d,
                0x33,0x33,0x37,0x1e
        }
        
};


#if !(defined NSK2_RPC) &&  !(defined VERIFIER_TEST)

int stop_release_ecm = 0;

void NSK2HARM_StopReleaseECM(){
	stop_release_ecm = 1;
	return;
}

NSK2HARM_ResumeReleaseECM(){
	stop_release_ecm = 0;
	return;
}
void NSK2HARM_SetCATestNumber(int ecm_test_num, int i, int j){
	return;
}

#endif
void WaitSec(
      NDS_UBYTE num_of_sec
)
{
	unsigned int i;

#if 0    
	for(i=0; i<1000;i++)
	BKNI_Delay(num_of_sec * 1000 );
#else
    for(i=0; i<1000;i++)
        BKNI_Sleep(num_of_sec);  /* wait in ms */

#endif
	return;
}
#if 0
int waitForRcvEcm(int max, int timer)
{
	DWORD rv = 0;

	EcmCount = 0;
	MaxEcm = max;

	Waiting4ECM = TRUE;
/*
	ResetEvent(RcvEcmSem);
	*/
	if(max == 1)
		sprintf(Tmp,"Waiting for 1 ECM packet\n");
	else if(max == 0)
		sprintf(Tmp,"No ECM should be received\n");
	else
		sprintf(Tmp,"Waiting for at least %d ECM packets\n", max);
	DebugPrint(Tmp);

	/*
BKNI_WaitForEvent(RcvEcmSem, BKNI_INFINITE);
*/
/*
	if(WaitForSingleObject(RcvEcmSem, timer*1000) != WAIT_TIMEOUT) {
		Waiting4ECM = FALSE;
		return FALSE;
	}

	*/
	Waiting4ECM = FALSE;
	return TRUE;
}

#endif




void DoCAEcmTest401(void) 
{
    NDS_STATUS32 status;
    
	sprintf((char *)prn_buf,"\nEcm Test 401  Stream Scr2\n");
    DebugPrint(prn_buf);
	num_of_ecms = 0;
	ecm_test_num = 401;

	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

	if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
	
    WaitSec(20);
	if (num_of_ecms >= 2)
		sprintf((char *)prn_buf,"PASSED \n");
	else
		sprintf((char *)prn_buf,"FAILED \n");
	DebugPrint(prn_buf);

	NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
	
}

void DoCAEcmTest404(void) 
{
	NDS_STATUS32 status;

	sprintf((char *)prn_buf,"\nEcm Test 404  Stream Scr2\n");
	DebugPrint(prn_buf);
	ecm_test_num = 404;
	num_of_ecms = 0;

	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);
	
	if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_10_PID)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
 WaitSec(20);
	if (num_of_ecms > 0)
		sprintf((char *)prn_buf," FAILED \n");
	else
		sprintf((char *)prn_buf,"  PASSED \n");
	DebugPrint(prn_buf);

	NSK2HDX_StopEcm(gXConnection,ECM_TEST_10_PID);
}

void DoCAEcmTest405(void) 
{
	NDS_STATUS32 status;

	sprintf((char *)prn_buf,"\nEcm Test 405  Stream Scr2\n");
	DebugPrint(prn_buf);
	num_of_ecms = 0;
	ecm_test_num = 405;

	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

	if (!( status = NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID))== NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_StopEcm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
 WaitSec(20);
	if (num_of_ecms > 0)
		sprintf((char *)prn_buf," FAILED \n");
	else
		sprintf((char *)prn_buf," PASSED \n");
	DebugPrint(prn_buf);


}

void DoCAEcmTest414(void) 
{
	NDS_STATUS32 status;

	num_of_ecms = 0;
	ecm_test_num = 414;

	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

	sprintf((char *)prn_buf,"\nEcm Test 414 \n");
	DebugPrint(prn_buf);
	
	if (!( status = NSK2HDX_RequestEcm(gXConnection, ECM_TEST_1_PID)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_ReqestEcm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}

	NSK2HARM_StopReleaseECM();

 WaitSec(25);
	if (num_of_ecms <= 2)
		sprintf((char *)prn_buf,"Passed \n");
	else
		sprintf((char *)prn_buf,"Failed \n");
	DebugPrint(prn_buf);
	/*dont call NSK2HDX_StopEcm. Call it in test 415
	NSK2HDX_StopEcm(x_connection,ECM_TEST_1_PID);
*/
	sprintf((char *)prn_buf,"Test 415 must be followed\n");
	DebugPrint(prn_buf);
}

void DoCAEcmTest415(void) 
{
	NDS_STATUS32 status;
	int i;

	num_of_ecms = 0;
	ecm_test_num = 415;

	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

	sprintf((char *)prn_buf,"\nEcm Test 415 Stream Scr2\n");
	DebugPrint(prn_buf);

	for (i=0; i<2 ; i++) {
		if (ecm_msg[i].ecm_buf_ptr) {
			DebugPrint("NSK2HARM_EcmProcessingFinished\n" );
	/*NSK2HARM_EcmProcessingFinished(i);*/
			NSK2HDX_EcmProcessingFinished(ECM_TEST_1_PID,ECMBufPointer[i], ECMPolarity[i]);
			
		}
	}

	NSK2HARM_ResumeReleaseECM();

/*
	waitForRcvEcm(2, 20);
*/
 WaitSec(20);
	if (num_of_ecms >= 2)
		sprintf((char *)prn_buf,"PASSED \n");
	else
		sprintf((char *)prn_buf,"FAILED \n");
	DebugPrint(prn_buf);

	NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
}

void DoCAEcmTest420(void) 
{
    NDS_STATUS32 status;
    
    sprintf((char *)prn_buf,"Ecm Test 420 - 2 Ecms same Pid using different x_connections  ");
    printf(prn_buf);
    num_of_ecms = 0;
    ecm_test_num = 420;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection1,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
        printf(prn_buf);
    }
    /*
	waitForRcvEcm(4, 20);
*/
    WaitSec(40);
    if (num_of_ecms >= 4)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);
    
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
    NSK2HDX_StopEcm(gXConnection1,ECM_TEST_1_PID);
}

void DoCAEcmTest421(void) 
{
    NDS_STATUS32 status;
    
    sprintf((char *)prn_buf,"Ecm Test 421  Release Ecm buffer I");
    printf(prn_buf);
    num_of_ecms = 0;
    ecm_test_num = 421;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection1,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
        printf(prn_buf);
    }

	NSK2HARM_StopReleaseECM();

 	WaitSec(20);
    if (num_of_ecms <= 4)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);
    sprintf((char *)prn_buf,"Test 422 must be followed");
    printf(prn_buf);
    Sleep(2); /* delaying the debug message..

    /*dont call NSK2HDX_StopEcm. Call it in test 422
    NSK2HDX_StopEcm(x_connection,ECM_TEST_1_PID);
    NSK2HDX_StopEcm(x_connection1,ECM_TEST_1_PID); */


}

void DoCAEcmTest422(void) 
{
    int i;
    
    sprintf((char *)prn_buf,"Ecm Test 422 Release Bcm buffer II ");
    printf(prn_buf);
    num_of_ecms = 0;
    ecm_test_num = 422;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    for (i=0; i<4 ; i++) {

		printf("i = %d, ecmpid = %x\n", i, ecm_msg[i].ecm_pid); 
		if (ecm_msg[i].ecm_pid != 0) {
/*
			NSK2HARM_EcmProcessingFinished(i);
*/

		NSK2HDX_EcmProcessingFinished(ECM_TEST_1_PID,ECMBufPointer[i], ECMPolarity[i]);
		
}
	}
/*
	waitForRcvEcm(4, 20);
*/
	NSK2HARM_ResumeReleaseECM();

	WaitSec(25);

    if (num_of_ecms >= 4)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);

	

    NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
    NSK2HDX_StopEcm(gXConnection1,ECM_TEST_1_PID);
}


void DoCAEcmTest424(void) 
{
	NDS_STATUS32 status;

	sprintf((char *)prn_buf,"Ecm Test 424 using 2 different pids ,different x_connections ");
	printf(prn_buf);
	num_of_ecms = 0;
	ecm_test_num = 424;
	
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

	if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
		printf(prn_buf);
	}
	if (!( status = NSK2HDX_RequestEcm(gXConnection1,ECM_TEST_4_PID)) == NSK2HDX_OK)	{
		sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
		printf(prn_buf);
	}
	/*
	waitForRcvEcm(4, 20);
*/
		WaitSec(25);

	if (num_of_ecms >= 4)
		sprintf((char *)prn_buf,"PASSED ");
	else
		sprintf((char *)prn_buf,"FAILED ");
	printf(prn_buf);
	
	NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
	NSK2HDX_StopEcm(gXConnection1,ECM_TEST_4_PID);
}

void DoCAEcmTest425(void) 
{
	 NDS_STATUS32 status;

	 sprintf((char *)prn_buf,"Ecm Test 425 using 2 different pids ,same x_connections ");
	 printf(prn_buf);
	 num_of_ecms = 0;
	 ecm_test_num = 425;

	 NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

	 if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
		 sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
		 printf(prn_buf);
	 }
	 if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_4_PID)) == NSK2HDX_OK)	{
		 sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
		 printf(prn_buf);
	 }
	 /*
	 waitForRcvEcm(4, 20);
*/
		 WaitSec(25);

	 if (num_of_ecms >= 4)
		 sprintf((char *)prn_buf,"PASSED ");
	 else
		 sprintf((char *)prn_buf,"FAILED ");
	 printf(prn_buf);

	 NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
	/* NSK2HDX_StopEcm(gXConnection1,ECM_TEST_4_PID);*/
}

void DoCAEcmTest426() 
{
	NDS_STATUS32 status;

	sprintf((char *)prn_buf,"ECM TEST 426 using 2 Ecms same polarity ");
	printf(prn_buf);
	num_of_ecms = 0;
	ecm_test_num = 426;

	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

	if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() failed (%d) ", status );
		printf(prn_buf);
	}
	WaitSec(4);

	if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() failed (%d) ", status );
		printf(prn_buf);
	}
	/*
	waitForRcvEcm(2, 10);
*/
		WaitSec(25);

	if (num_of_ecms >= 2)
		sprintf((char *)prn_buf,"Passed ");
	else
		sprintf((char *)prn_buf,"Failed ");
	printf(prn_buf);

	NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
}

void DoCAEcmTest432(void) 
{
    NDS_STATUS32 status;
    
    sprintf((char *)prn_buf,"Ecm Test 432 using 2 Ecms same pid ,different x_connections, 1 enabled , 1 disabled ");
    printf(prn_buf);
    num_of_ecms = 0;
    ecm_test_num = 425;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
        printf(prn_buf);
    }
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
     
    if (!( status = NSK2HDX_RequestEcm(gXConnection1,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
        printf(prn_buf);
    }
 /*
    waitForRcvEcm(2, 20);
*/
	 WaitSec(40);

    /* To check that they arrived ONLY for x_connection and not for x_connection1 */
    if (num_of_ecms >= 2)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);
    
    NSK2HDX_StopEcm(gXConnection1,ECM_TEST_1_PID);

}



void DoCAEcmTest451(void) 
{
    NDS_STATUS32 status;
    
    sprintf((char *)prn_buf,"Ecm Test 451 using 3 Ecms same pid ,different x_connections");
    printf(prn_buf);
    num_of_ecms = 0;
    ecm_test_num = 451;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
        printf(prn_buf);
    }
        
    if (!( status = NSK2HDX_RequestEcm(gXConnection1,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
        printf(prn_buf);
    }

    if (!( status = NSK2HDX_RequestEcm(gXConnection2,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection2, status );
        printf(prn_buf);
    }
   /*
    waitForRcvEcm(6, 60);
*/
	   WaitSec(40);

    /* To check that they arrived ONLY for x_connection and not for x_connection1 */
    if (num_of_ecms >= 6)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);
    
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
	 NSK2HDX_StopEcm(gXConnection1,ECM_TEST_1_PID);
	  NSK2HDX_StopEcm(gXConnection2,ECM_TEST_1_PID);

}
void DoCAEcmTest454(void) 
{
    NDS_STATUS32 status;
    
    sprintf((char *)prn_buf,"Ecm Test 454 using 3 Ecms different pid ,different x_connections ");
    printf(prn_buf);
    
	num_of_ecms = 0;
    ecm_test_num = 454;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
        printf(prn_buf);
    }
    
    if (!( status = NSK2HDX_RequestEcm(gXConnection1,ECM_TEST_4_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection2,ECM_TEST_5_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection2, status );
        printf(prn_buf);
    }
     /*
    waitForRcvEcm(6, 60);
 */
  WaitSec(40);
    if (num_of_ecms >= 6)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);
   
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
    NSK2HDX_StopEcm(gXConnection1,ECM_TEST_4_PID);
    NSK2HDX_StopEcm(gXConnection2,ECM_TEST_5_PID);
    
}

void DoCAEcmTest460(void) 
{
    NDS_STATUS32 status;
    NDS_UBYTE i, StrMatch = 1;
   
	sprintf((char *)prn_buf,"Ecm Test 460  \n LongExm!");
    printf(prn_buf);

    num_of_ecms = 0;
    ecm_test_num = 460;
       
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_8_PID)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() failed (%d) ", status );
        printf(prn_buf);
    }
    /*
	waitForRcvEcm(2, 20);
*/
	 WaitSec(40);
	/* When ECM arrive - the data should be in test_data[] */
    
    for(i=0; i< 180 ;i++)
    {
		if( (ecm_msg[0].ecm_buf_ptr[i] != LongECM[0][i]) && (ecm_msg[1].ecm_buf_ptr[i] != LongECM[1][i]) )
        {
            sprintf(prn_buf, "Data Received is incorect, Unexpected value in buffer at byte = %d,receive - 0x%02X, expected 0x%02X \n", i+1,ecm_msg[0].ecm_buf_ptr[i],LongECM[0][i]);	
            printf(prn_buf);							
            StrMatch = 0;
            break;
        }     
    }

    if(StrMatch) {
        sprintf(prn_buf, "ECM Data received properly\n");
        printf(prn_buf);
        sprintf((char *)prn_buf,"PASSED ");
        printf(prn_buf);
    } else { 
		sprintf((char *)prn_buf,"FAILED ");
		printf(prn_buf);
    }
    
	NSK2HDX_StopEcm(gXConnection,ECM_TEST_8_PID);
}

void DoCAEcmTest483(void) 
{
    NDS_STATUS32 status;
    
    sprintf((char *)prn_buf,"Ecm Test 483 using 6 Ecms same pid ,different x_connections ");
    printf(prn_buf);

    num_of_ecms = 0;
    ecm_test_num = 483;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection1,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection2,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection3, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection3,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection4, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection4,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection5, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection5,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection6, status );
        printf(prn_buf);
    }
    /*
    waitForRcvEcm(12, 120);
*/
		WaitSec(25);

    if (num_of_ecms >= 12)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);
    
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
	NSK2HDX_StopEcm(gXConnection1,ECM_TEST_1_PID);
	NSK2HDX_StopEcm(gXConnection2,ECM_TEST_1_PID);
	NSK2HDX_StopEcm(gXConnection3,ECM_TEST_1_PID);
	NSK2HDX_StopEcm(gXConnection4,ECM_TEST_1_PID);
    NSK2HDX_StopEcm(gXConnection5,ECM_TEST_1_PID);    
}

void DoCAEcmTest484(void) 
{
    NDS_STATUS32 status;
    
    sprintf((char *)prn_buf,"Ecm Test 484 using 6 Ecms different pid ,different x_connections ");
    printf(prn_buf);

    num_of_ecms = 0;
    ecm_test_num = 484;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
        printf(prn_buf);
    }
    
    if (!( status = NSK2HDX_RequestEcm(gXConnection1,ECM_TEST_2_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection2,ECM_TEST_3_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection3, status );
        printf(prn_buf);
    }
    
    if (!( status = NSK2HDX_RequestEcm(gXConnection3,ECM_TEST_4_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection4, status );
        printf(prn_buf);
    }

    if (!( status = NSK2HDX_RequestEcm(gXConnection4,ECM_TEST_5_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection5, status );
        printf(prn_buf);
    }
		#if 1
    if (!( status = NSK2HDX_RequestEcm(gXConnection5,ECM_TEST_6_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection6, status );
        printf(prn_buf);
    }

	#endif
/*
    waitForRcvEcm(12, 120);
*/
	WaitSec(40);

    /* To check that they arrived ONLY for x_connection and not for x_connection1 */
    if (num_of_ecms >= 12)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);
    
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
    NSK2HDX_StopEcm(gXConnection1,ECM_TEST_2_PID);
    NSK2HDX_StopEcm(gXConnection2,ECM_TEST_3_PID);
    NSK2HDX_StopEcm(gXConnection3,ECM_TEST_4_PID);


	NSK2HDX_StopEcm(gXConnection4,ECM_TEST_5_PID);
	#if 1
    NSK2HDX_StopEcm(gXConnection5,ECM_TEST_6_PID);  
#endif
}

void DoCAEcmTest485(void) 
{
    NDS_STATUS32 status;
    
    sprintf((char *)prn_buf,"Ecm Test 485 using 6 Ecms different pid ,SAME x_connection ");
    printf(prn_buf);

    num_of_ecms = 0;
    ecm_test_num = 485;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_1_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
        printf(prn_buf);
    }
    
    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_2_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_3_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection3, status );
        printf(prn_buf);
    }
    
    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_4_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection4, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_5_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection5, status );
        printf(prn_buf);
    }
    if (!( status = NSK2HDX_RequestEcm(gXConnection,ECM_TEST_6_PID)) == NSK2HDX_OK)	{
        sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection6, status );
        printf(prn_buf);
    }
    /*
    waitForRcvEcm(12, 120);
*/
		WaitSec(40);

    if (num_of_ecms >= 12)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);
    
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_1_PID);
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_2_PID);
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_3_PID);
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_4_PID);
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_5_PID);
    NSK2HDX_StopEcm(gXConnection,ECM_TEST_6_PID);  
}

void DoCAEcmTest486(void) 
{

    NDS_STATUS32 status;
    NDS_USHORT EcmPid;  

    sprintf((char *)prn_buf,"Ecm Test 486 using 36 Ecms different pid ,different x_connections");
    printf(prn_buf);

    num_of_ecms = 0;
    ecm_test_num = 486;
    
	NSK2HARM_SetCATestNumber(ecm_test_num, 0, 0);

    for (EcmPid = 0x500 ; EcmPid < 0x506; EcmPid++) {
		if (!( status = NSK2HDX_RequestEcm(gXConnection,EcmPid)) == NSK2HDX_OK)	{
			sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection, status );
			printf(prn_buf);
		}
	    
		if (!( status = NSK2HDX_RequestEcm(gXConnection1,EcmPid)) == NSK2HDX_OK)	{
			sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection1, status );
			printf(prn_buf);
		}
	    
		if (!( status = NSK2HDX_RequestEcm(gXConnection2,EcmPid)) == NSK2HDX_OK)	{
			sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection2, status );
			printf(prn_buf);
		}
		if (!( status = NSK2HDX_RequestEcm(gXConnection3,EcmPid)) == NSK2HDX_OK)	{
			sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection3, status );
			printf(prn_buf);
		}
		if (!( status = NSK2HDX_RequestEcm(gXConnection4,EcmPid)) == NSK2HDX_OK)	{
			sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection4, status );
			printf(prn_buf);
		}
		if (!( status = NSK2HDX_RequestEcm(gXConnection5,EcmPid)) == NSK2HDX_OK)	{
			sprintf((char *)prn_buf, "NSK2HDX_RequestEcm() with X=%x failed (%d) ", gXConnection5, status );
			printf(prn_buf);
		}
    }
   /*
   waitForRcvEcm(36, 120);
*/
	   WaitSec(40);

    if (num_of_ecms >= 36)
        sprintf((char *)prn_buf,"PASSED ");
    else
        sprintf((char *)prn_buf,"FAILED ");
    printf(prn_buf);
    
  for (EcmPid = 0x500 ; EcmPid < 0x506; EcmPid++) {
    
	  NSK2HDX_StopEcm(gXConnection, EcmPid);
	  NSK2HDX_StopEcm(gXConnection1,EcmPid);
      NSK2HDX_StopEcm(gXConnection2,EcmPid);
      NSK2HDX_StopEcm(gXConnection3,EcmPid);
      NSK2HDX_StopEcm(gXConnection4,EcmPid);
      NSK2HDX_StopEcm(gXConnection5,EcmPid);
  }

}


#if !(defined NSK2_RPC) &&  !(defined VERIFIER_TEST)

void HARM_EcmArrived (unsigned long x_connection, unsigned short ecm_pid, unsigned char *ecm, unsigned char polarity)
{
	unsigned long i;
	XConnection_t *hXConn = (XConnection_t *)x_connection; 
	/*
	if(!Waiting4ECM)
		return;
*/
/*
	NDS_OS_Enter_Critical();
*/
	ecm_msg[EcmCount].x_connection = x_connection;
	ecm_msg[EcmCount].ecm_pid = ecm_pid;
	ecm_msg[EcmCount].ecm_polarity = polarity;
/*
	printf("i = %d, ecmpid = %x\n", EcmCount, ecm_msg[EcmCount].ecm_pid); 
*/
	if(ecm) {
		memcpy(ecm_msg[EcmCount].ecm_buf_ptr, ecm, ECM_LENGTH);
		ECMBufPointer[EcmCount] = ecm;
		ECMPolarity[EcmCount] = polarity;
	}

	EcmCount++;

	if(EcmCount >= MaxEcm){
	/*
		NDS_OS_ReleaseSemaphore(RcvEcmSem);
*/
		}
/*
	NDS_OS_Exit_Critical();
*/
	if(ca_test_num == 616){
		switch(num_of_ecms){
			case 0:
					HDX_ExtendedSetDescrambler(gXConnection,0x200, 8, ControlWord_1,1);
					HDX_ExtendedSetDescrambler(gXConnection,0x280, 8, ControlWord_1,1);
				break;
			case 1:
					HDX_ExtendedSetDescrambler(gXConnection,0x200, 8, ControlWord_2,0);
					HDX_ExtendedSetDescrambler(gXConnection,0x280, 8, ControlWord_2,0);
				break;
			case 2:
					HDX_ExtendedSetDescrambler(gXConnection,0x200, 8, ControlWord_3,1);
					HDX_ExtendedSetDescrambler(gXConnection,0x280, 8, ControlWord_3,1);
				break;
			case 3:
					HDX_ExtendedSetDescrambler(gXConnection,0x200, 8, ControlWord_4,0);
					HDX_ExtendedSetDescrambler(gXConnection,0x280, 8, ControlWord_4,0);
				
				break;
		}
			
	
	}

	if(ca_test_num == 627){
		switch(num_of_ecms){
			case 0:
				HDX_ExtendedSetDescrambler(gXConnection,0x200, 8, control_data_V1,1);
				break;
			case 1:
				HDX_ExtendedSetDescrambler(gXConnection,0x281, 8, control_data_A1,1);
						
				break;
		
			case 2:
				HDX_ExtendedSetDescrambler(gXConnection,0x200, 8, control_data_V2,0);
				break;
			case 3:
				HDX_ExtendedSetDescrambler(gXConnection,0x281, 8, control_data_A2,0);
				break;
			case 4:
				HDX_ExtendedSetDescrambler(gXConnection,0x200, 8, control_data_V1,1);
				break;
			case 5:
				HDX_ExtendedSetDescrambler(gXConnection,0x281, 8, control_data_A1,1);
						
				break;
		
			case 6:
				HDX_ExtendedSetDescrambler(gXConnection,0x200, 8, control_data_V2,0);
				break;
			case 7:
				HDX_ExtendedSetDescrambler(gXConnection,0x281, 8, control_data_A2,0);
						
				break;
		
		}
			
	
	}

	num_of_ecms ++;

    sprintf((char *)prn_buf,"ECM no. %d received on X = %x, pid = %x, polarity = %x, %x\n", num_of_ecms, x_connection, ecm_pid, polarity, ecm);
	DebugPrint(prn_buf);
	if((num_of_ecms==4) && (ca_test_num == 616) )num_of_ecms =0;
	
	if((num_of_ecms==8) && (ca_test_num ==627))num_of_ecms =0;
#if 1

	DebugPrint("ECM_PAYLOAD :\n");

	for (i=0 ; i<180 ; i++) {
		
		if (i && i%16 ==0) {
			DebugPrint("\n");
		}

		sprintf((char *)prn_buf, "%02x ", ecm[i]);
		DebugPrint(prn_buf);
	}
#endif	


	if(!stop_release_ecm){
		
			EcmCount--;
		NSK2HDX_EcmProcessingFinished(ecm_pid,ECMBufPointer[EcmCount], polarity);
	
		
	}
	

}
#endif
