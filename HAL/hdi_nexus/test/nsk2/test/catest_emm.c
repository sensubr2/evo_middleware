
#include "bstd.h"

#include "bkni.h"

#include "highhdi121.h"
#define NDS_STATUS32 NDS_STATUS
#define DWORD unsigned long

#define FALSE false
#define TRUE true
#define DebugPrint printf
#define Sleep BKNI_Sleep
#define BKNI_INFINITE -1

#define STATUS_OK NSK2HDX_OK
#define STATUS_FAIL NSK2HDX_FAIL

#define EMM_LENGTH 204

#define  LONG_WAIT    20
#define  SHORT_WAIT   9
#define  NO_WAIT      0

#define T221_EXPECTED_COUNT 14
#define T223_EXPECTED_COUNT 1
#define T224_EXPECTED_COUNT 1
#define T225_EXPECTED_COUNT 1
#define T226_EXPECTED_COUNT 1
#define T227_EXPECTED_COUNT 1
#define T228_EXPECTED_COUNT 1
#define T229_EXPECTED_COUNT 1
#define T230_EXPECTED_COUNT 1
#define T231_EXPECTED_COUNT 1
#define T232_EXPECTED_COUNT 1
#define T233_EXPECTED_COUNT 1
#define T234_EXPECTED_COUNT 1
#define T235_EXPECTED_COUNT 1
#define T236_EXPECTED_COUNT 1
#define T237_EXPECTED_COUNT 2
#define T238_EXPECTED_COUNT 4
#define T239_EXPECTED_COUNT 5
#define T240_EXPECTED_COUNT 8
#define T251_EXPECTED_COUNT 50
#define T262_EXPECTED_COUNT 12
#define T263_EXPECTED_COUNT 12

static NDS_UBYTE prn_buf[256];

static char			Tmp[256];
static int			EmmOverflowCount=0;
static NDS_STATUS32	ReturnVal = STATUS_OK;

int					num_of_emms, emm_test_num;
unsigned char		EmmBuf[200][256], EmmBufStatus[200], ExpectedByte[8]={0,0,0,0,0,0,0,0};
unsigned long EMMBufPointer[200];
int					expected_emm_count, EmmCount=0, MaxEmm=0, Waiting4EMM = FALSE;	

NDS_UBYTE EmmNDS[] = { 
	0x10,0x01,0x11,0x01,0x21,0x01,0x31,0x01,0x11,0x02,0x20,0x02,0x21,0x02,0x31,0x02,0x11,0x03,0x21,0x03,
	0x30,0x03,0x31,0x03,0x11,0x04,0x21,0x04,0x31,0x04,0x21,0x05,0x31,0x05,0x11,0x06,0x31,0x06,0x11,0x07,
	0x21,0x07,0x11,0x08,0x21,0x08,0x31,0x08,0x11,0x09,0x21,0x0a,0x31,0x0b,0x10,0x21,0x11,0x21,0x21,0x21,
	0x31,0x21,0x10,0x31,0x11,0x31,0x21,0x31,0x31,0x31,0x10,0x41,0x11,0x41,0x21,0x41,0x31,0x41,0x10,0x51,
	0x11,0x51,0x21,0x51,0x31,0x51,0x11,0x61,0x21,0x61,0x31,0x61,0x11,0x71,0x11,0x81,0x11,0x91,0x11,0xa1
};

extern NDS_ULONG gXConnection;


#if 0

int waitForRcvEmm(int max, int timer)
{
	EmmCount = 0;
	MaxEmm = max;

	Waiting4EMM = TRUE;
	ResetEvent(RcvEmmSem);
	
	if(max == 0)
		sprintf(Tmp,"No EMM should be arrived");
	else
		sprintf(Tmp,"Waiting for some Emm packets");
	DebugPrint(Tmp);

	if(WaitForSingleObject(RcvEmmSem, timer*1000) != WAIT_TIMEOUT) {
		Waiting4EMM = FALSE;
		return FALSE;
	}
	
	Waiting4EMM = FALSE;
	return TRUE;
}

#endif
#if !(defined NSK2_RPC) &&  !(defined VERIFIER_TEST)

int release_emm =1;

void NSK2HARM_StopReleaseEMM(){
	release_emm = 0;
}

void NSK2HARM_ResumeReleaseEMM(){
	release_emm = 1;
}
#endif
void DoCAEmmTest201(void) 
{
    NDS_STATUS32 status;
	NSK2HDX_EMM_FILTER filter;
    
	sprintf((char *)prn_buf,"Emm Test 201 - Pid filtering test");
    DebugPrint(prn_buf);
	num_of_emms = 0;
	emm_test_num = 201;
	memset(&filter, 0 , sizeof(filter));
	filter.emm_pid = 0xc1;

	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
	/*
	waitForRcvEmm(2, 10);
*/
    WaitSec(15);

	if (num_of_emms == 1)
		ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s received = %d expecting 1 EMM.\n", ReturnVal?"Failed":"Passed", num_of_emms);
	DebugPrint(prn_buf);
	
	NSK2HDX_StopEmm(gXConnection);
	
}

void DoCAEmmTest202(void) 
{
    NDS_STATUS32 status;
	NSK2HDX_EMM_FILTER filter;
    
	sprintf((char *)prn_buf,"emm Test 202 Disable Reception ");
    DebugPrint(prn_buf);
	num_of_emms = 0;
	emm_test_num = 202;
	memset(&filter, 0 , sizeof(filter));
	filter.emm_pid = 0xc1;

	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
	if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_StopEmm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
	/*
	waitForRcvEmm(0, 10);
*/
	WaitSec(20);

	if (num_of_emms == 0)
		ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);
}

void DoCAEmmTest203(void) 
{
    NDS_STATUS32 status;
	NSK2HDX_EMM_FILTER filter;
    
	sprintf((char *)prn_buf,"emm Test 203 filter according to TID only");
    DebugPrint(prn_buf);
	num_of_emms = 0;
	emm_test_num = 203;
	memset(&filter, 0 , sizeof(filter));
	filter.emm_pid = 0xc1;
	filter.table_id[2] = 0x82;
	filter.table_id_flag[2] = NSK2HDX_ENABLE_TID;

	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
	/*
	waitForRcvEmm(2, 10);
*/
		WaitSec(20);

	if (num_of_emms == 1)
		ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

	NSK2HDX_StopEmm(gXConnection);
}

void DoCAEmmTest204(void) 
{
    NDS_STATUS32 status;
	NSK2HDX_EMM_FILTER filter;
    
	sprintf((char *)prn_buf,"emm Test 204 filter according to TID only II ");
    DebugPrint(prn_buf);

	num_of_emms = 0;
	emm_test_num = 204;
	memset(&filter, 0 , sizeof(filter));
	filter.emm_pid = 0xc1;
	filter.table_id[2] = 0x82;
	memset(&(filter.table_id_flag[0]), NSK2HDX_ENABLE_TID, 16);
	filter.table_id_flag[2] = NSK2HDX_DISABLE_TID;

	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
	/*	
	waitForRcvEmm(0, 10);
*/
		WaitSec(20);

	if (num_of_emms == 0)
		ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

	NSK2HDX_StopEmm(gXConnection);

}

void DoCAEmmTest206(void) 
{
    NDS_STATUS32 status;
	NSK2HDX_EMM_FILTER filter;
    
	sprintf((char *)prn_buf,"EMM Test 206  ID address filtering ");
    DebugPrint(prn_buf);
	num_of_emms = 0;
	emm_test_num = 206;
	ExpectedByte[0] = 0x47;
	ExpectedByte[1] = 0x20;

	memset(&filter, 0 , sizeof(filter));
	filter.emm_pid = 0xc4;
	filter.table_id[2] = 0x82;
	filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 3;
    filter.filter_def[0].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[0].filter_address[3] = 0xb;
    filter.filter_def[0].filter_address_mask[3] = 0xff;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[1].filter_address[2] = 0x0b;
    filter.filter_def[1].filter_address_mask[2] = 0xff;
    filter.filter_def[2].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[2].filter_address[1] = 0x0b;
    filter.filter_def[2].filter_address_mask[1] = 0xff;

	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
		/*
	waitForRcvEmm(2, 10);
*/
			WaitSec(15);

        /* pls check bytes 29,30 are 0x10,01 */
        
	if (num_of_emms == 1)
		ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

	NSK2HDX_StopEmm(gXConnection);

}

void DoCAEmmTest207(void) 
{
    NDS_STATUS32 status;
	NSK2HDX_EMM_FILTER filter;
    
	sprintf((char *)prn_buf,"emm Test 207  ID address filtering - different address ");
    DebugPrint(prn_buf);
	num_of_emms = 0;
	emm_test_num = 207;
	memset(&filter, 0 , sizeof(filter));
	filter.emm_pid = 0xc5;
	filter.table_id[2] = 0x82;
	filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 3;
    filter.filter_def[0].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[0].filter_address[3] = 0xb;
    filter.filter_def[0].filter_address_mask[3] = 0xff;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[1].filter_address[2] = 0xb;
    filter.filter_def[1].filter_address_mask[2] = 0xff;
    filter.filter_def[2].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[2].filter_address[1] = 0xb;
    filter.filter_def[2].filter_address_mask[1] = 0xff;

	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
		/*
	waitForRcvEmm(0, 10);
*/	
  WaitSec(20);

	if (num_of_emms == 0)
		ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

	NSK2HDX_StopEmm(gXConnection);
}

void DoCAEmmTest209(void) 
{
    NDS_STATUS32 status;
	NSK2HDX_EMM_FILTER filter;
    
	sprintf((char *)prn_buf,"emm Test 209 ID address filtering  without  TID filter ");
    DebugPrint(prn_buf);
	num_of_emms = 0;
	emm_test_num = 209;
	memset(&filter, 0 , sizeof(filter));
	filter.emm_pid = 0xc4;
	filter.table_id[2] = 0x82;
	filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 3;
    filter.filter_def[0].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[0].filter_address[3] = 0xb;
    filter.filter_def[0].filter_address_mask[3] = 0xff;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[1].filter_address[2] = 0xb;
    filter.filter_def[1].filter_address_mask[2] = 0xff;
    filter.filter_def[2].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[2].filter_address[1] = 0xb;
    filter.filter_def[2].filter_address_mask[1] = 0xff;
	
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
	/*	
	waitForRcvEmm(2, 10);
*/
		WaitSec(20);

	if (num_of_emms == 1)
		ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

	NSK2HDX_StopEmm(gXConnection);
}

void DoCAEmmTest210(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
    sprintf((char *)prn_buf,"EMM Test 210  Reg #1 ID & Bitmap ");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 210;
    ExpectedByte[0] = 0x10;
    ExpectedByte[1] = 0x01;
	ExpectedByte[2] = 0x11;
    ExpectedByte[3] = 0x01;

    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc8;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 3;
    filter.filter_def[0].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[0].filter_address[3] = 0xb;
    filter.filter_def[0].filter_address_mask[3] = 0xff;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[1].filter_address[2] = 4;
    filter.filter_def[1].filter_address_mask[2] = 0xff;
    filter.filter_def[2].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[2].filter_address[1] = 4;
    filter.filter_def[2].filter_address_mask[1] = 0xff;
    
    NSK2HARM_SetCATestNumber(0, emm_test_num, 0);
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
    waitForRcvEmm(2, 10);
    */	
    WaitSec(15);
    
    /* pls check bytes 29,30 are 0x10,01 0x,11,01 */
    
    if (num_of_emms == 2)
        sprintf((char *)prn_buf,"PASSED");
    else
        sprintf((char *)prn_buf,"FAILED");
    DebugPrint(prn_buf);
    
    NSK2HDX_StopEmm(gXConnection);
}

void DoCAEmmTest211(void) 
{
    NDS_STATUS32 status;
	NSK2HDX_EMM_FILTER filter;
    
	sprintf((char *)prn_buf,"emm Test 211  LongExm");
    DebugPrint(prn_buf);
	num_of_emms = 0;
	emm_test_num = 211;
	memset(&filter, 0 , sizeof(filter));
	filter.emm_pid = 0xc1;
	filter.table_id[2] = 0x82;
	filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 3;
    filter.filter_def[0].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[0].filter_address[3] = 0xb;
    filter.filter_def[0].filter_address_mask[3] = 0xff;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[1].filter_address[2] = 0xb;
    filter.filter_def[1].filter_address_mask[2] = 0xff;
    filter.filter_def[2].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[2].filter_address[1] = 0xb;
    filter.filter_def[2].filter_address_mask[1] = 0xff;
	
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
		DebugPrint(prn_buf);
	}
	/*
	waitForRcvEmm(2, 10);
*/
		WaitSec(20);

	if (num_of_emms == 1)
		ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

	NSK2HDX_StopEmm(gXConnection);
}

void DoCAEmmTest212(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
    sprintf((char *)prn_buf,"emm Test 212 - bitmap addressing filter test for reg. 4 as type of reg. 3");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 212;
	ExpectedByte[0] = 0x31;
	ExpectedByte[1] = 0x01;

    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc8;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 5;
    filter.filter_def[4].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[4].filter_address[1] = 0xb;    /* Address = 0,b.0,b */
    filter.filter_def[4].filter_address_mask[1] = 0xff;
    filter.filter_def[4].filter_address[3] = 0xb;
    filter.filter_def[4].filter_address_mask[3] = 0xff;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    
    /* PLS check bytes 29, 30 should be 0x31,01 */
    /*
	waitForRcvEmm(2, 10);
*/
		WaitSec(20);

    if (num_of_emms == 1)
        ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);
    
    NSK2HDX_StopEmm(gXConnection);
}


void DoCAEmmTest213(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
    sprintf((char *)prn_buf,"emm Test 213 - bitmap addressing filter test for reg. 4 as type of reg. 2");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 213;
	ExpectedByte[0] = 0x21;
	ExpectedByte[1] = 0x01;

    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc8;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 5;
    filter.filter_def[4].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[4].filter_address[2] = 0xb;    /* Address = 0,0,b,b ; the Emm packet has address of 0,0,0b,0 */
    filter.filter_def[4].filter_address_mask[2] = 0xff;
    filter.filter_def[4].filter_address[3] = 0xb;
    filter.filter_def[4].filter_address_mask[3] = 0xff;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    
    /* PLS check bytes 29, 30 should be 0x21,01 */
    /*
	waitForRcvEmm(2, 10);
*/
		WaitSec(20);

    if (num_of_emms == 1)
        ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);
    
    NSK2HDX_StopEmm(gXConnection);
}

void DoCAEmmTest214(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
    sprintf((char *)prn_buf,"emm Test 214 ID  addressing filter test for reg. 5 as type of  reg #1");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 214;
	ExpectedByte[0] = 0x10;
	ExpectedByte[1] = 0x01;

    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc9;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 6;
    filter.filter_def[5].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[5].filter_address[3] = 0xb;    /* Address = 0,b.0,b */
    filter.filter_def[5].filter_address_mask[3] = 0xff;
#if 0
	 filter.filter_def[5].filter_address[1] = 0xb;    /* Address = 0,b.0,b */
    filter.filter_def[5].filter_address_mask[1] = 0xff;
   #endif 
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    
    /* PLS check bytes 29, 30 should be 0x10,01 */
    /*
	waitForRcvEmm(2, 10);
*/
		WaitSec(15);

    if (num_of_emms == 1)
        ReturnVal = STATUS_OK;
	else
		ReturnVal = STATUS_FAIL;

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);
  
    NSK2HDX_StopEmm(gXConnection);

}

void DoCAEmmTest221(void) 
{
    int i;
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
	
	expected_emm_count = T221_EXPECTED_COUNT;
	num_of_emms = 0;
	emm_test_num = 221;
	memset(&filter, 0 , sizeof(filter));
	filter.emm_pid = 0xc7;
    
	sprintf((char *)prn_buf,"emm Test 221 - TID filtering ");
    DebugPrint(prn_buf);
	
	sprintf((char *)prn_buf,"Requesting EMM on gXConnection %d\n", gXConnection);
	DebugPrint(prn_buf);

	for (i=2;i<16;i++) {
		filter.table_id[i] = 0x80 + i;
		filter.table_id_flag[i] = NSK2HDX_ENABLE_TID;
	}
	
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
	}
	/*
	waitForRcvEmm(expected_emm_count, 20);
*/
	WaitSec(15);

	if (num_of_emms != expected_emm_count) {
		sprintf((char *)prn_buf, "Expecting %d Emm, received %d", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

	if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
		sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
	}

}

void DoCAEmmTest223(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T223_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 223;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
	ExpectedByte[0] = 0x33;
    
	sprintf((char *)prn_buf,"emm Test 223 - TID #83 filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on gXConnection %d\n", gXConnection);
    DebugPrint(prn_buf);
  
    filter.table_id[3] = 0x83;
    filter.table_id_flag[3] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);     
    }
    /*
	waitForRcvEmm(2, 20);
*/
	WaitSec(15);

    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x33 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest224(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T223_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 224;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x32;
	
	sprintf((char *)prn_buf,"emm Test 224 - TID #82 filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on gXConnection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    	WaitSec(20);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x32 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)\n", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest225(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T225_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 225;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x37;
	
	sprintf((char *)prn_buf,"emm Test 226 - TID #87 filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[7] = 0x87;
    filter.table_id_flag[7] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    	WaitSec(20);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x37 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest226 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T226_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 226;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x36;
	
	sprintf((char *)prn_buf,"emm Test 226 - TID #86 filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[6] = 0x86;
    filter.table_id_flag[6] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    	WaitSec(20);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x36 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest227(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T227_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 227;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x35;

	sprintf((char *)prn_buf,"emm Test 228 - TID #85 filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[5] = 0x85;
    filter.table_id_flag[5] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    	WaitSec(20);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x35 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest228(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T228_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 228;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x34;
	
	sprintf((char *)prn_buf,"emm Test 228 - TID #84 filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[4] = 0x84;
    filter.table_id_flag[4] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    	WaitSec(15);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x34 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest229(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T229_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 225;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x42;
	
	sprintf((char *)prn_buf,"emm Test 229 - TID #8B filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[11] = 0x8b;
    filter.table_id_flag[11] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    	WaitSec(20);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x42 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}


void DoCAEmmTest230(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T230_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 230;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x41;
	
	sprintf((char *)prn_buf,"emm Test 230 - TID #8A filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[10] = 0x8A;
    filter.table_id_flag[10] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    	WaitSec(20);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x41 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest231(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T231_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 225;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x39;
	
	sprintf((char *)prn_buf,"emm Test 226 - TID #89 filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[9] = 0x89;
    filter.table_id_flag[9] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    WaitSec(20);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x39 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest232(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T232_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 225;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x38;
	
	sprintf((char *)prn_buf,"emm Test 232 - TID #88 filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[8] = 0x88;
    filter.table_id_flag[8] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    WaitSec(15);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x38 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest233(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T233_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 233;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x46;
	
	sprintf((char *)prn_buf,"emm Test 233 - TID #8f filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[15] = 0x8f;
    filter.table_id_flag[15] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    WaitSec(20);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x46 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest234(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T234_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 234;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x45;
	
	sprintf((char *)prn_buf,"emm Test 234 - TID #8E filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[14] = 0x8E;
    filter.table_id_flag[14] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);     
    }
    /*
	waitForRcvEmm(2, 20);
    */
    WaitSec(15);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x45 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest235(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T235_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 235;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x44;
	
	sprintf((char *)prn_buf,"emm Test 235 - TID #8D filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[13] = 0x8D;
    filter.table_id_flag[13] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(2, 20);
    */
    WaitSec(15);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x44 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest236(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T236_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 236;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x43;
	
	sprintf((char *)prn_buf,"emm Test 236 - TID #8C filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[12] = 0x8C;
    filter.table_id_flag[12] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(2, 20);
    */
    WaitSec(20);
    /* pls check you got just 1 EMM (not more) and byte 33 value = 0x43 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest237(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T237_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 225;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x32;
	ExpectedByte[1] = 0x33;
	
	sprintf((char *)prn_buf,"emm Test 237 - TID #82,#83 filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
      
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID;
    filter.table_id[3] = 0x83;
    filter.table_id_flag[3] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(3, 20);
    */
    WaitSec(15);
    /* pls check you got just 2 EMM (not more) and byte 33 value = 0x32, 0x33 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}


void DoCAEmmTest238(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T238_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 238;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x32;
	ExpectedByte[1] = 0x37;
	ExpectedByte[2] = 0x38;
	ExpectedByte[3] = 0x46;
	
	sprintf((char *)prn_buf,"emm Test 237 - TID #82,#87, #88, #8F filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID;
    filter.table_id[7] = 0x87;
    filter.table_id_flag[7] = NSK2HDX_ENABLE_TID;
    filter.table_id[8] = 0x88;
    filter.table_id_flag[8] = NSK2HDX_ENABLE_TID;
    filter.table_id[15] = 0x8f;
    filter.table_id_flag[15] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
/*
    waitForRcvEmm(5, 20);
    */
    WaitSec(15);
    /* pls check you got only 4 EMM (not more) and bytes 32,33 value = 0x32, 0x37, 0x38 , 0x46 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest239(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T239_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 239;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x32;
	ExpectedByte[1] = 0x36;
	ExpectedByte[2] = 0x38;
	ExpectedByte[3] = 0x41;
	ExpectedByte[4] = 0x44;

	sprintf((char *)prn_buf,"emm Test 239 - TID #82,#86, #88, #8A, #8D filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
     
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID;
    filter.table_id[6] = 0x86;
    filter.table_id_flag[6] = NSK2HDX_ENABLE_TID;
    filter.table_id[8] = 0x88;
    filter.table_id_flag[8] = NSK2HDX_ENABLE_TID;
    filter.table_id[10] = 0x8A;
    filter.table_id_flag[10] = NSK2HDX_ENABLE_TID;
    filter.table_id[13] = 0x8D;
    filter.table_id_flag[13] = NSK2HDX_ENABLE_TID;
    
    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(6, 20);
    */
    WaitSec(20);
    /* pls check you got only 5 EMM (not more) and byte 33 value = 0x32, 0x36, 0x38 ,0x41, 0x44 */
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}

void DoCAEmmTest240(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
	expected_emm_count = T240_EXPECTED_COUNT;
    num_of_emms = 0;
    emm_test_num = 240;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc7;
    ExpectedByte[0] = 0x32;
	ExpectedByte[1] = 0x33;
	ExpectedByte[2] = 0x35;
	ExpectedByte[3] = 0x36;
	ExpectedByte[4] = 0x43;
	ExpectedByte[5] = 0x44;
	ExpectedByte[6] = 0x45;
	ExpectedByte[7] = 0x46;
	
	sprintf((char *)prn_buf,"emm Test 240 - TID #82,#83, #85, #86,#8c, #8D , #8e, #8f  filtering  ");
    DebugPrint(prn_buf);
    
    sprintf((char *)prn_buf,"Requesting EMM on x_connection %d", gXConnection);
    DebugPrint(prn_buf);
    
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID;
    filter.table_id[3] = 0x83;
    filter.table_id_flag[3] = NSK2HDX_ENABLE_TID;
    filter.table_id[5] = 0x85;
    filter.table_id_flag[5] = NSK2HDX_ENABLE_TID;
    filter.table_id[6] = 0x86;
    filter.table_id_flag[6] = NSK2HDX_ENABLE_TID;
    filter.table_id[12] = 0x8C;
    filter.table_id_flag[12] = NSK2HDX_ENABLE_TID;
    filter.table_id[13] = 0x8D;
    filter.table_id_flag[13] = NSK2HDX_ENABLE_TID;
    filter.table_id[14] = 0x8E;
    filter.table_id_flag[14] = NSK2HDX_ENABLE_TID;
    filter.table_id[15] = 0x8F;
    filter.table_id_flag[15] = NSK2HDX_ENABLE_TID;

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);    
    }
    /*
	waitForRcvEmm(9, 20);
    */
     WaitSec(20);
    /* pls check you got only  8 EMMs (not more) and byte 33 value = 0x32, 0x33,0x35, 0x36, 0x42, 0x43, 0x44, 0x45*/
	if (num_of_emms != expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
		DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

    if (!( status = NSK2HDX_StopEmm(gXConnection)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "HDX_StopEmm() failed (%d)", status );
        DebugPrint(prn_buf);
    }
}


void DoCAEmmTest251 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"emm Test 251 - Comprehensive NDS filtering Reg 0,1,2");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 251;
    expected_emm_count = T251_EXPECTED_COUNT;

    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 3;
    filter.filter_def[0].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[0].filter_address[0] = 0x55;
    filter.filter_def[0].filter_address[1] = 0x55;
    filter.filter_def[0].filter_address[2] = 0x55;
    filter.filter_def[0].filter_address[3] = 0x0b;
    filter.filter_def[0].filter_address_mask[0] = 0xaa;
    filter.filter_def[0].filter_address_mask[1] = 0xaa;
    filter.filter_def[0].filter_address_mask[2] = 0xaa;
    filter.filter_def[0].filter_address_mask[3] = 0xff;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[1].filter_address[0] = 0x55;
    filter.filter_def[1].filter_address[1] = 0x55;
    filter.filter_def[1].filter_address[2] = 0x0b;
    filter.filter_def[1].filter_address[3] = 0x55;
    filter.filter_def[1].filter_address_mask[0] = 0x00;
    filter.filter_def[1].filter_address_mask[1] = 0x00;
    filter.filter_def[1].filter_address_mask[2] = 0xff;
    filter.filter_def[1].filter_address_mask[3] = 0x00;
    filter.filter_def[2].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[2].filter_address[0] = 0x55;
    filter.filter_def[2].filter_address[1] = 0x0b;
    filter.filter_def[2].filter_address[2] = 0x55;
    filter.filter_def[2].filter_address[3] = 0x55;
    filter.filter_def[2].filter_address_mask[0] = 0xaa;
    filter.filter_def[2].filter_address_mask[1] = 0xff;
    filter.filter_def[2].filter_address_mask[2] = 0x00;
    filter.filter_def[2].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(20);

	NSK2HDX_StopEmm(gXConnection);

    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

	
}
    
void DoCAEmmTest252 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"EMM  Test 252 - Comprehensive NDS filtering Reg 1,2,3");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 252;
    expected_emm_count = T251_EXPECTED_COUNT;
    
	memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 4;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[1].filter_address[0] = 0x55;
    filter.filter_def[1].filter_address[1] = 0x55;
    filter.filter_def[1].filter_address[2] = 0x55;
    filter.filter_def[1].filter_address[3] = 0x0b;
    filter.filter_def[1].filter_address_mask[0] = 0xaa;
    filter.filter_def[1].filter_address_mask[1] = 0xaa;
    filter.filter_def[1].filter_address_mask[2] = 0xaa;
    filter.filter_def[1].filter_address_mask[3] = 0xff;
    filter.filter_def[2].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[2].filter_address[0] = 0x55;
    filter.filter_def[2].filter_address[1] = 0x55;
    filter.filter_def[2].filter_address[2] = 0x0b;
    filter.filter_def[2].filter_address[3] = 0x55;
    filter.filter_def[2].filter_address_mask[0] = 0x00;
    filter.filter_def[2].filter_address_mask[1] = 0x00;
    filter.filter_def[2].filter_address_mask[2] = 0xff;
    filter.filter_def[2].filter_address_mask[3] = 0x00;
    filter.filter_def[3].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[3].filter_address[0] = 0x55;
    filter.filter_def[3].filter_address[1] = 0x0b;
    filter.filter_def[3].filter_address[2] = 0x55;
    filter.filter_def[3].filter_address[3] = 0x55;
    filter.filter_def[3].filter_address_mask[0] = 0xaa;
    filter.filter_def[3].filter_address_mask[1] = 0xff;
    filter.filter_def[3].filter_address_mask[2] = 0x00;
    filter.filter_def[3].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(15);
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);
 
}

void DoCAEmmTest253 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"emm Test 253 - Comprehensive NDS filtering Reg 2,3,4");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 253;
    expected_emm_count = T251_EXPECTED_COUNT;
    
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 5;
    filter.filter_def[2].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[2].filter_address[0] = 0x55;
    filter.filter_def[2].filter_address[1] = 0x55;
    filter.filter_def[2].filter_address[2] = 0x55;
    filter.filter_def[2].filter_address[3] = 0x0b;
    filter.filter_def[2].filter_address_mask[0] = 0xaa;
    filter.filter_def[2].filter_address_mask[1] = 0xaa;
    filter.filter_def[2].filter_address_mask[2] = 0xaa;
    filter.filter_def[2].filter_address_mask[3] = 0xff;
    filter.filter_def[3].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[3].filter_address[0] = 0x55;
    filter.filter_def[3].filter_address[1] = 0x55;
    filter.filter_def[3].filter_address[2] = 0x0b;
    filter.filter_def[3].filter_address[3] = 0x55;
    filter.filter_def[3].filter_address_mask[0] = 0x00;
    filter.filter_def[3].filter_address_mask[1] = 0x00;
    filter.filter_def[3].filter_address_mask[2] = 0xff;
    filter.filter_def[3].filter_address_mask[3] = 0x00;
    filter.filter_def[4].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[4].filter_address[0] = 0x55;
    filter.filter_def[4].filter_address[1] = 0x0b;
    filter.filter_def[4].filter_address[2] = 0x55;
    filter.filter_def[4].filter_address[3] = 0x55;
    filter.filter_def[4].filter_address_mask[0] = 0xaa;
    filter.filter_def[4].filter_address_mask[1] = 0xff;
    filter.filter_def[4].filter_address_mask[2] = 0x00;
    filter.filter_def[4].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(20);
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

}
void DoCAEmmTest254 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"emm Test 254 - Comprehensive NDS filtering Reg 3,4,5");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 254;
    expected_emm_count = T251_EXPECTED_COUNT;
    
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 6;
    filter.filter_def[3].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[3].filter_address[0] = 0x55;
    filter.filter_def[3].filter_address[1] = 0x55;
    filter.filter_def[3].filter_address[2] = 0x55;
    filter.filter_def[3].filter_address[3] = 0x0b;
    filter.filter_def[3].filter_address_mask[0] = 0xaa;
    filter.filter_def[3].filter_address_mask[1] = 0xaa;
    filter.filter_def[3].filter_address_mask[2] = 0xaa;
    filter.filter_def[3].filter_address_mask[3] = 0xff;
    filter.filter_def[4].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[4].filter_address[0] = 0x55;
    filter.filter_def[4].filter_address[1] = 0x55;
    filter.filter_def[4].filter_address[2] = 0x0b;
    filter.filter_def[4].filter_address[3] = 0x55;
    filter.filter_def[4].filter_address_mask[0] = 0x00;
    filter.filter_def[4].filter_address_mask[1] = 0x00;
    filter.filter_def[4].filter_address_mask[2] = 0xff;
    filter.filter_def[4].filter_address_mask[3] = 0x00;
    filter.filter_def[5].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[5].filter_address[0] = 0x55;
    filter.filter_def[5].filter_address[1] = 0x0b;
    filter.filter_def[5].filter_address[2] = 0x55;
    filter.filter_def[5].filter_address[3] = 0x55;
    filter.filter_def[5].filter_address_mask[0] = 0xaa;
    filter.filter_def[5].filter_address_mask[1] = 0xff;
    filter.filter_def[5].filter_address_mask[2] = 0x00;
    filter.filter_def[5].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(20);
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

}
void DoCAEmmTest255 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"emm Test 255 - Comprehensive NDS filtering Reg 4,5,6");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 255;
    expected_emm_count = T251_EXPECTED_COUNT;
    
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 7;
    filter.filter_def[4].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[4].filter_address[0] = 0x55;
    filter.filter_def[4].filter_address[1] = 0x55;
    filter.filter_def[4].filter_address[2] = 0x55;
    filter.filter_def[4].filter_address[3] = 0x0b;
    filter.filter_def[4].filter_address_mask[0] = 0xaa;
    filter.filter_def[4].filter_address_mask[1] = 0xaa;
    filter.filter_def[4].filter_address_mask[2] = 0xaa;
    filter.filter_def[4].filter_address_mask[3] = 0xff;
    filter.filter_def[5].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[5].filter_address[0] = 0x55;
    filter.filter_def[5].filter_address[1] = 0x55;
    filter.filter_def[5].filter_address[2] = 0x0b;
    filter.filter_def[5].filter_address[3] = 0x55;
    filter.filter_def[5].filter_address_mask[0] = 0x00;
    filter.filter_def[5].filter_address_mask[1] = 0x00;
    filter.filter_def[5].filter_address_mask[2] = 0xff;
    filter.filter_def[5].filter_address_mask[3] = 0x00;
    filter.filter_def[6].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[6].filter_address[0] = 0x55;
    filter.filter_def[6].filter_address[1] = 0x0b;
    filter.filter_def[6].filter_address[2] = 0x55;
    filter.filter_def[6].filter_address[3] = 0x55;
    filter.filter_def[6].filter_address_mask[0] = 0xaa;
    filter.filter_def[6].filter_address_mask[1] = 0xff;
    filter.filter_def[6].filter_address_mask[2] = 0x00;
    filter.filter_def[6].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(15);
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

}
void DoCAEmmTest256 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"EMM  Test 256 - Comprehensive NDS filtering Reg 5,6,7");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 256;
    expected_emm_count = T251_EXPECTED_COUNT;
    
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 8;
    filter.filter_def[5].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[5].filter_address[0] = 0x55;
    filter.filter_def[5].filter_address[1] = 0x55;
    filter.filter_def[5].filter_address[2] = 0x55;
    filter.filter_def[5].filter_address[3] = 0x0b;
    filter.filter_def[5].filter_address_mask[0] = 0xaa;
    filter.filter_def[5].filter_address_mask[1] = 0xaa;
    filter.filter_def[5].filter_address_mask[2] = 0xaa;
    filter.filter_def[5].filter_address_mask[3] = 0xff;
    filter.filter_def[6].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[6].filter_address[0] = 0x55;
    filter.filter_def[6].filter_address[1] = 0x55;
    filter.filter_def[6].filter_address[2] = 0x0b;
    filter.filter_def[6].filter_address[3] = 0x55;
    filter.filter_def[6].filter_address_mask[0] = 0x00;
    filter.filter_def[6].filter_address_mask[1] = 0x00;
    filter.filter_def[6].filter_address_mask[2] = 0xff;
    filter.filter_def[6].filter_address_mask[3] = 0x00;
    filter.filter_def[7].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[7].filter_address[0] = 0x55;
    filter.filter_def[7].filter_address[1] = 0x0b;
    filter.filter_def[7].filter_address[2] = 0x55;
    filter.filter_def[7].filter_address[3] = 0x55;
    filter.filter_def[7].filter_address_mask[0] = 0xaa;
    filter.filter_def[7].filter_address_mask[1] = 0xff;
    filter.filter_def[7].filter_address_mask[2] = 0x00;
    filter.filter_def[7].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(20);
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

}
    
void DoCAEmmTest257 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"EMM  Test 257 - Comprehensive NDS filtering Reg 6,7,0");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 257;
    expected_emm_count = T251_EXPECTED_COUNT;
    
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 8;
    filter.filter_def[6].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[6].filter_address[0] = 0x55;
    filter.filter_def[6].filter_address[1] = 0x55;
    filter.filter_def[6].filter_address[2] = 0x55;
    filter.filter_def[6].filter_address[3] = 0x0b;
    filter.filter_def[6].filter_address_mask[0] = 0xaa;
    filter.filter_def[6].filter_address_mask[1] = 0xaa;
    filter.filter_def[6].filter_address_mask[2] = 0xaa;
    filter.filter_def[6].filter_address_mask[3] = 0xff;
    filter.filter_def[7].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[7].filter_address[0] = 0x55;
    filter.filter_def[7].filter_address[1] = 0x55;
    filter.filter_def[7].filter_address[2] = 0x0b;
    filter.filter_def[7].filter_address[3] = 0x55;
    filter.filter_def[7].filter_address_mask[0] = 0x00;
    filter.filter_def[7].filter_address_mask[1] = 0x00;
    filter.filter_def[7].filter_address_mask[2] = 0xff;
    filter.filter_def[7].filter_address_mask[3] = 0x00;
    filter.filter_def[0].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[0].filter_address[0] = 0x55;
    filter.filter_def[0].filter_address[1] = 0x0b;
    filter.filter_def[0].filter_address[2] = 0x55;
    filter.filter_def[0].filter_address[3] = 0x55;
    filter.filter_def[0].filter_address_mask[0] = 0xaa;
    filter.filter_def[0].filter_address_mask[1] = 0xff;
    filter.filter_def[0].filter_address_mask[2] = 0x00;
    filter.filter_def[0].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(20);
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

}
    
void DoCAEmmTest258 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"EMM  Test 258 - Comprehensive NDS filtering Reg 7,0,1");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 258;
    expected_emm_count = T251_EXPECTED_COUNT;
    
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 8;
    filter.filter_def[7].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[7].filter_address[0] = 0x55;
    filter.filter_def[7].filter_address[1] = 0x55;
    filter.filter_def[7].filter_address[2] = 0x55;
    filter.filter_def[7].filter_address[3] = 0x0b;
    filter.filter_def[7].filter_address_mask[0] = 0xaa;
    filter.filter_def[7].filter_address_mask[1] = 0xaa;
    filter.filter_def[7].filter_address_mask[2] = 0xaa;
    filter.filter_def[7].filter_address_mask[3] = 0xff;
    filter.filter_def[0].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[0].filter_address[0] = 0x55;
    filter.filter_def[0].filter_address[1] = 0x55;
    filter.filter_def[0].filter_address[2] = 0x0b;
    filter.filter_def[0].filter_address[3] = 0x55;
    filter.filter_def[0].filter_address_mask[0] = 0x00;
    filter.filter_def[0].filter_address_mask[1] = 0x00;
    filter.filter_def[0].filter_address_mask[2] = 0xff;
    filter.filter_def[0].filter_address_mask[3] = 0x00;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[1].filter_address[0] = 0x55;
    filter.filter_def[1].filter_address[1] = 0x0b;
    filter.filter_def[1].filter_address[2] = 0x55;
    filter.filter_def[1].filter_address[3] = 0x55;
    filter.filter_def[1].filter_address_mask[0] = 0xaa;
    filter.filter_def[1].filter_address_mask[1] = 0xff;
    filter.filter_def[1].filter_address_mask[2] = 0x00;
    filter.filter_def[1].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(20);
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

}
    
void DoCAEmmTest259 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"EMM  Test 259 - Comprehensive NDS filtering Reg 0,3,7");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 259;
    expected_emm_count = T251_EXPECTED_COUNT;
    
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 8;
    filter.filter_def[0].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[0].filter_address[0] = 0x55;
    filter.filter_def[0].filter_address[1] = 0x55;
    filter.filter_def[0].filter_address[2] = 0x55;
    filter.filter_def[0].filter_address[3] = 0x0b;
    filter.filter_def[0].filter_address_mask[0] = 0xaa;
    filter.filter_def[0].filter_address_mask[1] = 0xaa;
    filter.filter_def[0].filter_address_mask[2] = 0xaa;
    filter.filter_def[0].filter_address_mask[3] = 0xff;
    filter.filter_def[3].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[3].filter_address[0] = 0x55;
    filter.filter_def[3].filter_address[1] = 0x55;
    filter.filter_def[3].filter_address[2] = 0x0b;
    filter.filter_def[3].filter_address[3] = 0x55;
    filter.filter_def[3].filter_address_mask[0] = 0x00;
    filter.filter_def[3].filter_address_mask[1] = 0x00;
    filter.filter_def[3].filter_address_mask[2] = 0xff;
    filter.filter_def[3].filter_address_mask[3] = 0x00;
    filter.filter_def[7].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[7].filter_address[0] = 0x55;
    filter.filter_def[7].filter_address[1] = 0x0b;
    filter.filter_def[7].filter_address[2] = 0x55;
    filter.filter_def[7].filter_address[3] = 0x55;
    filter.filter_def[7].filter_address_mask[0] = 0xaa;
    filter.filter_def[7].filter_address_mask[1] = 0xff;
    filter.filter_def[7].filter_address_mask[2] = 0x00;
    filter.filter_def[7].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */ WaitSec(15);
    
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

}

void DoCAEmmTest260 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"EMM  Test 260 - Comprehensive NDS filtering Reg 1,4,6");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 260;
    expected_emm_count = T251_EXPECTED_COUNT;
    
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 7;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[1].filter_address[0] = 0x55;
    filter.filter_def[1].filter_address[1] = 0x55;
    filter.filter_def[1].filter_address[2] = 0x55;
    filter.filter_def[1].filter_address[3] = 0x0b;
    filter.filter_def[1].filter_address_mask[0] = 0xaa;
    filter.filter_def[1].filter_address_mask[1] = 0xaa;
    filter.filter_def[1].filter_address_mask[2] = 0xaa;
    filter.filter_def[1].filter_address_mask[3] = 0xff;
    filter.filter_def[4].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[4].filter_address[0] = 0x55;
    filter.filter_def[4].filter_address[1] = 0x55;
    filter.filter_def[4].filter_address[2] = 0x0b;
    filter.filter_def[4].filter_address[3] = 0x55;
    filter.filter_def[4].filter_address_mask[0] = 0x00;
    filter.filter_def[4].filter_address_mask[1] = 0x00;
    filter.filter_def[4].filter_address_mask[2] = 0xff;
    filter.filter_def[4].filter_address_mask[3] = 0x00;
    filter.filter_def[6].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[6].filter_address[0] = 0x55;
    filter.filter_def[6].filter_address[1] = 0x0b;
    filter.filter_def[6].filter_address[2] = 0x55;
    filter.filter_def[6].filter_address[3] = 0x55;
    filter.filter_def[6].filter_address_mask[0] = 0xaa;
    filter.filter_def[6].filter_address_mask[1] = 0xff;
    filter.filter_def[6].filter_address_mask[2] = 0x00;
    filter.filter_def[6].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(20);
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

}

void DoCAEmmTest261 (void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    int i;

    sprintf((char *)prn_buf,"EMM  Test 261 - Comprehensive NDS filtering Reg 6,5,1");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 261;
    expected_emm_count = T251_EXPECTED_COUNT;
    
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID_NDS;
    filter.num_of_filters= 7;
    filter.filter_def[6].filter_type = NSK2HDX_LABEL_01;
    filter.filter_def[6].filter_address[0] = 0x55;
    filter.filter_def[6].filter_address[1] = 0x55;
    filter.filter_def[6].filter_address[2] = 0x55;
    filter.filter_def[6].filter_address[3] = 0x0b;
    filter.filter_def[6].filter_address_mask[0] = 0xaa;
    filter.filter_def[6].filter_address_mask[1] = 0xaa;
    filter.filter_def[6].filter_address_mask[2] = 0xaa;
    filter.filter_def[6].filter_address_mask[3] = 0xff;
    filter.filter_def[5].filter_type = NSK2HDX_LABEL_02;
    filter.filter_def[5].filter_address[0] = 0x55;
    filter.filter_def[5].filter_address[1] = 0x55;
    filter.filter_def[5].filter_address[2] = 0x0b;
    filter.filter_def[5].filter_address[3] = 0x55;
    filter.filter_def[5].filter_address_mask[0] = 0x00;
    filter.filter_def[5].filter_address_mask[1] = 0x00;
    filter.filter_def[5].filter_address_mask[2] = 0xff;
    filter.filter_def[5].filter_address_mask[3] = 0x00;
    filter.filter_def[1].filter_type = NSK2HDX_LABEL_03;
    filter.filter_def[1].filter_address[0] = 0x55;
    filter.filter_def[1].filter_address[1] = 0x0b;
    filter.filter_def[1].filter_address[2] = 0x55;
    filter.filter_def[1].filter_address[3] = 0x55;
    filter.filter_def[1].filter_address_mask[0] = 0xaa;
    filter.filter_def[1].filter_address_mask[1] = 0xff;
    filter.filter_def[1].filter_address_mask[2] = 0x00;
    filter.filter_def[1].filter_address_mask[3] = 0x00;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(expected_emm_count, 20);
    */
    WaitSec(20);
    NSK2HDX_StopEmm(gXConnection);
    
    if (num_of_emms < expected_emm_count) {
        sprintf((char *)prn_buf, "Expecting %d Emm, received %d\n", expected_emm_count, num_of_emms);
        DebugPrint(prn_buf);
		ReturnVal = STATUS_FAIL;
	} else {
		ReturnVal = STATUS_OK;
	}

	sprintf((char *)prn_buf,"%s\n", ReturnVal?"Failed":"Passed");
	DebugPrint(prn_buf);

}

void DoCAEmmTest262(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
    
    sprintf((char *)prn_buf,"emm Test 262  Multiple Emm I");
    DebugPrint(prn_buf);
    num_of_emms = 0;
    emm_test_num = 262;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID;
    
	NSK2HARM_SetCATestNumber(0, emm_test_num, 0);

	NSK2HARM_StopReleaseEMM();

    if (!( status = NSK2HDX_RequestEmm(gXConnection, &filter)) == NSK2HDX_OK) {
        sprintf((char *)prn_buf, "NSK2HDX_RequestEmm() failed (%d) ", status );
        DebugPrint(prn_buf);
    }
    /*
	waitForRcvEmm(10, 20);
*/
		WaitSec(10);

    if (num_of_emms == 10)
        sprintf((char *)prn_buf,"PASSED");
	else
		sprintf((char *)prn_buf,"FAILED");
	DebugPrint(prn_buf);
    
}

void DoCAEmmTest263(void) 
{
    NDS_STATUS32 status;
    NSK2HDX_EMM_FILTER filter;
     int i;
    
    sprintf((char *)prn_buf,"emm Test 263 Multiple Emm II");
    DebugPrint(prn_buf); 
    num_of_emms = 0;
    emm_test_num = 263;
    memset(&filter, 0 , sizeof(filter));
    filter.emm_pid = 0xc0;
    filter.table_id[2] = 0x82;
    filter.table_id_flag[2] = NSK2HDX_ENABLE_TID;

    for (i=0;i< 10; i++) {
		sprintf((char *)prn_buf,"Releasing Emm buffer num %d\n", i);
        DebugPrint(prn_buf);
   
		if (EmmBuf[i]) {
			DebugPrint("NSK2HARM_EmmProcessingFinished");
		/*	NSK2HARM_EmmProcessingFinished(i);*/
	/*	NSK2HDX_EcmProcessingFinished(NDS_ULONG x_connection,NDS_USHORT ecm_pid,NDS_UBYTE * ecm_buf,NDS_UBYTE polarity)
*/
		NSK2HDX_EmmProcessingFinished(EMMBufPointer[i]);
		num_of_emms--;
		}
	}
	
	NSK2HARM_ResumeReleaseEMM();
/*
	waitForRcvEmm(12, 20);
*/
	WaitSec(10);

    if (num_of_emms >= 12)
        sprintf((char *)prn_buf,"PASSED");
	else
		sprintf((char *)prn_buf,"FAILED");
	DebugPrint(prn_buf);
  
    NSK2HDX_StopEmm(gXConnection);

}

#if !(defined NSK2_RPC) &&  !(defined VERIFIER_TEST)

void HARM_EmmArrived(unsigned long x_connection, unsigned char *emm)
{
	unsigned long i;
	/*

	if(!Waiting4EMM)
		return;

	NDS_OS_Enter_Critical();
*/
	if(emm){
		memcpy(EmmBuf[EmmCount], emm, EMM_LENGTH);
		EMMBufPointer[EmmCount] = emm;
	}
	EmmCount++;
/*
	if(EmmCount >= MaxEmm)
		NDS_OS_ReleaseSemaphore(RcvEmmSem);

	NDS_OS_Exit_Critical();
*/
	num_of_emms ++;

	if(emm_test_num == 221) {

		sprintf((char *)prn_buf,"EMM no. %d, Bytes 32,33 = %02x, %02x\n", num_of_emms, emm[32], emm[33]);
		DebugPrint(prn_buf);

	} else if(emm_test_num == 210) {

		sprintf((char *)prn_buf,"EMM no. %d, Bytes 29, 30 = %02x, %02x Expected = %02x, %02x - %s\n", num_of_emms, emm[29], emm[30], ExpectedByte[num_of_emms*2-2], ExpectedByte[num_of_emms*2-1], (emm[29]==ExpectedByte[num_of_emms*2-2] && emm[30]==ExpectedByte[num_of_emms*2-1]? "passed":"failed")); 
		DebugPrint(prn_buf);
	
	} else if(emm_test_num == 206 || emm_test_num == 212 || emm_test_num == 213 || emm_test_num == 214) {

		sprintf((char *)prn_buf,"EMM no. %d, Bytes 29, 30 = %02x, %02x Expected = %02x, %02x - %s\n", num_of_emms, emm[29], emm[30], ExpectedByte[0], ExpectedByte[1], (emm[29]==ExpectedByte[0] && emm[30]==ExpectedByte[1]? "passed":"failed")); 
		DebugPrint(prn_buf);
	
	} else if(emm_test_num >= 223 && emm_test_num <= 240) {

		sprintf((char *)prn_buf,"EMM no. %d, Bytes 33 = %02x Expected = %02x - %s\n", num_of_emms, emm[33], ExpectedByte[num_of_emms-1], (emm[33]==ExpectedByte[num_of_emms-1]? "passed":"failed"));
		DebugPrint(prn_buf);
	
	} else if(emm_test_num >= 251 && emm_test_num <= 262) {

		sprintf((char *)prn_buf,"EMM no. %d, Bytes 29, 30 = %02x, %02x Expected = %02x, %02x - %s\n", num_of_emms, emm[29], emm[30], EmmNDS[num_of_emms*2-2], EmmNDS[num_of_emms*2-1], (emm[29]==EmmNDS[num_of_emms*2-2] && emm[30]==EmmNDS[num_of_emms*2-1]? "passed":"different"));
		DebugPrint(prn_buf);

	} else {

		/* num_of_emms_overflow ++; */
		sprintf((char *)prn_buf,"EMM no. %d received on X %d\n",num_of_emms, x_connection);
		DebugPrint(prn_buf);
		
		DebugPrint("EMM_PAYLOAD :\n");
		for (i=0 ; i<180 ; i++) {
			if (i && i%16 ==0) {
				DebugPrint("");
			}
			sprintf((char *)prn_buf, "%02x ", emm[i]);
			DebugPrint(prn_buf);
		}
	}
	#if 0
	for (i=0 ; i<180 ; i++) {
			if (i && i%16 ==0) {
				DebugPrint("");
			}
		sprintf((char *)prn_buf, "%02x ", emm[i]);

		DebugPrint(prn_buf);
		}
	#endif
	if(release_emm)
	NSK2HDX_EmmProcessingFinished(emm);
}
#endif
void HARM_EmmBufferOverflow(NDS_ULONG x_connection)
{
	DebugPrint("NSK2HDX_EMMBUFFER_OVERFLOW");
	EmmOverflowCount++;
}
