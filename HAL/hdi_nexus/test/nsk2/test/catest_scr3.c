#include <stdio.h>
#include "bstd.h"

#include "highhdi121.h"
#include "bkni.h"

#define NDS_BYTE NDS_UBYTE

NDS_UBYTE card_test_num;

/*
**  local data definitions
*/
static int smartcard_id = 0;
static NDS_UBYTE    buffer[ 512 ];
static NDS_ULONG	from_card_len=0;

static NDS_UBYTE configure_TA1;
static NDS_UBYTE configure_fc;
/*
**  ISO Answer To Reset data
*/
#define TS_NDS_BYTE 0x3f                                                                                  /* initial character in response to a Reset     */
static NDS_UBYTE    ResetData[] =
{TS_NDS_BYTE,0xfc,0x13, 0x25, 02, 0x50,00, 0x0f, 0x33, 0xb0, 0x08, 0xff, 0xff, 0x4a, 0x50, 0x90, 00, 00, 0x49,0x4f};

static NDS_BYTE    ResetData_9600[] =
{TS_NDS_BYTE,0xfc,0x11, 0x25, 02, 0x50,00, 0x0f, 0x33, 0xb0, 0x08, 0xff, 0xff, 0x4a, 0x50, 0x90, 00, 00, 0x49,0x4f};

static NDS_BYTE    ResetData_19200[] =
{TS_NDS_BYTE,0xfc,0x12, 0x25, 02, 0x50,00, 0x0f, 0x33, 0xb0, 0x08, 0xff, 0xff, 0x4a, 0x50, 0x90, 00, 00, 0x49,0x4f};

static NDS_BYTE    ResetData_76k[] =
{TS_NDS_BYTE,0xfc,0x14, 0x25, 02, 0x50,00, 0x0f, 0x33, 0xb0, 0x08, 0xff, 0xff, 0x4a, 0x50, 0x90, 00, 00, 0x49,0x4f};

static NDS_BYTE    ResetData_153k[] =
{TS_NDS_BYTE,0xfc,0x15, 0x25, 02, 0x50,00, 0x0f, 0x33, 0xb0, 0x08, 0xff, 0xff, 0x4a, 0x50, 0x90, 00, 00, 0x49,0x4f};

;static NDS_BYTE    ResetData_ta1_32[] =
{TS_NDS_BYTE,0xfc,0x32, 0x25, 02, 0x50,00, 0x0f, 0x33, 0xb0, 0x08, 0xff, 0xff, 0x4a, 0x50, 0x90, 00, 00, 0x49,0x4f};

static NDS_BYTE    ResetData_ta1_52[] =
{TS_NDS_BYTE,0xfc,0x52, 0x25, 02, 0x50,00, 0x0f, 0x33, 0xb0, 0x08, 0xff, 0xff, 0x4a, 0x50, 0x90, 00, 00, 0x49,0x4f};

#define RESET_DATA_LEN sizeof (ResetData)  /* 20 */

/*
**  ISO write data command
*/

#define ISO_CONFIGURE_TA1	0x76

#define WRITE_BR_LEN  20

static NDS_BYTE    WriteCmd_BR[] = {0x48,ISO_CONFIGURE_TA1, 0x00, 0x03,WRITE_BR_LEN};   /* will keep the BR unil 3 resets */
/* the data to set the proper BR is as above  ResetData_xx */
static NDS_BYTE    ResetData_Proper_BR[WRITE_BR_LEN];

#define CONFIGURE_BR_9K   0x11
#define CONFIGURE_BR_19K  0x12
#define CONFIGURE_BR_38K  0x13
#define CONFIGURE_BR_76K  0x14
#define CONFIGURE_BR_153K 0x15
#define CONFIGURE_CLK_32K 0x32
#define CONFIGURE_CLK_52K 0x52

#define CONFIGURE_NO_FC			0
#define CONFIGURE_FC_100USEC	1
#define CONFIGURE_FC_1MSEC      2
#define CONFIGURE_FC_25MSEC     3

/* command to write data to smart card          */

#define ISO_WRITE	0x4c

static NDS_BYTE    WriteData[] = {0,0,0,0,0,0,0,0,0};                 /* data to write                */
#define WRITE_DATA_LEN  sizeof (WriteData)

static NDS_BYTE    WriteCmd[] = {0x48,ISO_WRITE, 0x00, 0x00,WRITE_DATA_LEN};
#define WRITE_CMD_LEN sizeof (WriteCmd)

#define ISO_WRITE_2       0x26                                                            /* command to write data to smart card          */
#define WRITE_DATA_LEN_2  0
static NDS_BYTE    WriteCmd_2[] = { 0x48, ISO_WRITE_2, 0x00, 0x00, WRITE_DATA_LEN_2};

#define ISO_WRITE_3       0x26                                                           /* command to write data to smart card          */
static NDS_BYTE    WriteData_3[]= {0x00};                 /* data to write                */
#define WRITE_DATA_LEN_3  1
static NDS_BYTE    WriteCmd_3[] = { 0x48, ISO_WRITE_3, 0x00, 0x00, WRITE_DATA_LEN_3};

static NDS_BYTE    WriteCmd_Data_3[] = { 0x48, ISO_WRITE_3, 0x00, 0x00, WRITE_DATA_LEN_3,0x00};


#define ISO_WRITE_4       0x40                                                     /* command to write data to smart card          */
static NDS_BYTE    WriteData_4[254] = {0x00};                 /* data to write                */
 
#define WRITE_DATA_LEN_4   0xff
static NDS_BYTE    WriteCmd_4[] = { 0x48, ISO_WRITE_4, 0x00, 0x00, WRITE_DATA_LEN_4};

#define ISO_WRITE_5       0x72                                                     /* command to write data to smart card          */
#define WRITE_DATA_LEN_5  0xff
static NDS_BYTE    WriteCmd_5[] = { 0x48, ISO_WRITE_5, 0x00, 0x00, WRITE_DATA_LEN_5};

#define ISO_READ_5       0x74                                                           /* command to read data from smart card         */
#define READ_DATA_LEN_5   0xFF
static NDS_BYTE    ReadCmd_5[]= { 0x48, ISO_READ_5, 0x00, 0x00, READ_DATA_LEN_5};

#define ISO_READ_6       0x5A                                                           /* command to read data from smart card         */
#define READ_DATA_LEN_6   0x40
static NDS_BYTE    ReadCmd_6[]= { 0x48, ISO_READ_6, 0x11, 2, READ_DATA_LEN_6};

#define ISO_WRITE_6       0x40                                                     /* command to write data to smart card          */
static NDS_BYTE    WriteData_6[0x1B]= { 0x00};                 /* data to write                */
#define WRITE_DATA_LEN_6   0x1C
static NDS_BYTE    WriteCmd_6[] = { 0xD1, ISO_WRITE_6, 0x40, 0x80, WRITE_DATA_LEN_6};

#define ISO_READ_7       0x54                                                           /* command to read data from smart card         */
#define READ_DATA_LEN_7   8
static NDS_BYTE    ReadCmd_7[]= { 0xD3, ISO_READ_7, 0, 0, READ_DATA_LEN_7};

#define ISO_WRITE_FC_TIME       0x32                                                        /* command to write data to smart card          */
static NDS_UBYTE    WriteData_FC_TIME_100USEC = 1;                /* data to write                */
static NDS_UBYTE    WriteData_FC_TIME_1MSEC = 0x0a;               /* data to write                */
static NDS_UBYTE    WriteData_FC_TIME_25MSEC = 0xff;              /* data to write                */
static NDS_UBYTE    WriteData_NO_FC = 0;						  /* data to write                */
#define WRITE_DATA_LEN_FC_TIME   1
static NDS_BYTE    WriteCmd_FC_TIME[] = { 0x48, ISO_WRITE_FC_TIME,0,0,WRITE_DATA_LEN_FC_TIME};
static NDS_BYTE    WriteCmd_Data_FC_100Usec[] = { 0x48, ISO_WRITE_FC_TIME,0,0,WRITE_DATA_LEN_FC_TIME,1};
static NDS_BYTE    WriteCmd_Data_FC_1Msec[] = { 0x48, ISO_WRITE_FC_TIME,0,0,WRITE_DATA_LEN_FC_TIME,0x0a};
static NDS_BYTE    WriteCmd_Data_FC_25Msec[] = { 0x48, ISO_WRITE_FC_TIME,0,0,WRITE_DATA_LEN_FC_TIME,0xff};
static NDS_BYTE    WriteCmd_Data_NO_FC[] = { 0x48, ISO_WRITE_FC_TIME,0,0,WRITE_DATA_LEN_FC_TIME,0};

#define ISO_WRITE_PRE_NULL       0x7c                                                          /* command to write data to smart card          */
static NDS_BYTE    WriteData_PRE_NULL[]= {3,00,0xcc,00,0xee,00,00,00,00,00,00,00,00};                 /* data to write                */
static NDS_BYTE    WriteData_PRE_NULL_FF[]= {0xff,00,0xcc,00,0xee,00,00,00,00,00,00,00,00};                 /* data to write                */

#define WRITE_DATA_LEN_PRE_NULL   0x0d
static NDS_BYTE    WriteCmd_PRE_NULL[] = { 0x48, ISO_WRITE_PRE_NULL,0,0, WRITE_DATA_LEN_PRE_NULL};

static NDS_BYTE    WriteCmd_Data_PRE_NULL[] = { 0x48, ISO_WRITE_PRE_NULL,0,0, WRITE_DATA_LEN_PRE_NULL,3,00,0xcc,00,0xee,00,00,00,00,00,00,00,00};

static NDS_BYTE    WriteCmd_Data_PRE_NULL_FF[] = { 0x48, ISO_WRITE_PRE_NULL,0,0, WRITE_DATA_LEN_PRE_NULL,0xff,00,0xcc,00,0xee,00,00,00,00,00,00,00,00};

#define ISO_WRITE_NULL       0x72                         /* command to write data to smart card          */
static NDS_BYTE    WriteData_NULL[]= { 0x55,0xAA};                 /* data to write                */
#define WRITE_DATA_LEN_NULL   2   
static NDS_BYTE    WriteCmd_NULL[] = { 0x48, ISO_WRITE_NULL, 0, 0x00, WRITE_DATA_LEN_NULL};

#define ISO_WRITE_PRE_NULL_SW1       0x7c                                                            /* command to write data to smart card          */
static NDS_BYTE    WriteData_PRE_NULL_SW1[]= {00,00,0xcc,00,0xee,00,00,00,03,00,00,00,00};                 /* data to write                */
#define WRITE_DATA_LEN_PRE_NULL_SW1   0x0d
static NDS_BYTE    WriteCmd_PRE_NULL_SW1[] = { 0x48, ISO_WRITE_PRE_NULL_SW1, 0, 0x00, WRITE_DATA_LEN_PRE_NULL_SW1};

static NDS_BYTE    WriteCmd_Data_PRE_NULL_SW1[] = { 0x48, ISO_WRITE_PRE_NULL_SW1, 0, 0x00, WRITE_DATA_LEN_PRE_NULL_SW1,00,00,0xcc,00,0xee,00,00,00,03,00,00,00,00};


#define ISO_WRITE_NULL_SW1       0x72                                                           /* command to write data to smart card          */
static NDS_BYTE    WriteData_NULL_SW1[]= { 0x55,0xAA};                /* data to write                */
#define WRITE_DATA_LEN_NULL_SW1   2
static NDS_BYTE    WriteCmd_NULL_SW1[] = { 0x48, ISO_WRITE_NULL_SW1, 0x00, 0x00, WRITE_DATA_LEN_NULL_SW1}; 

#define ISO_WRITE_PRE_COMPLEMENT       0x7c 
static NDS_BYTE    WriteData_PRE_COMPLEMENT[]= {00,2,00,00,00,00,00,00,00,00,00,00,00};                 /* data to write                */
#define WRITE_DATA_LEN_PRE_COMPLEMENT   0x0d
static NDS_BYTE    WriteCmd_PRE_COMPLEMENT[] = { 0x48, ISO_WRITE_PRE_COMPLEMENT, 0, 0x00, WRITE_DATA_LEN_PRE_COMPLEMENT};

static NDS_BYTE    WriteCmd_Data_PRE_COMPLEMENT[] = {0x48, ISO_WRITE_PRE_COMPLEMENT, 0, 0x00, WRITE_DATA_LEN_PRE_COMPLEMENT,00,2,00,00,00,00,00,00,00,00,00,00,00};

#define ISO_WRITE_COMPLEMENT       0x72 
#define COMPLEMENT_ISO_WRITE       0x8d   /* ~ 0X72 */                                                           /* command to write data to smart card          */
static NDS_BYTE    WriteData_COMPLEMENT[]= {0x55,0xAA};                 /* data to write                */
#define WRITE_DATA_LEN_COMPLEMENT   2
static NDS_BYTE    WriteCmd_COMPLEMENT[] = { 0x48, ISO_WRITE_COMPLEMENT, 0x00, 0x00, WRITE_DATA_LEN_COMPLEMENT,0x55,0xAA};

#define ISO_WRITE_PRE_BYTE_VALUE_60       0x72                                                           /* command to write data to smart card          */
#define WRITE_DATA_LEN_BYTE_VALUE_60   9
static NDS_BYTE    WriteCmd_PRE_BYTE_VALUE_60[] = { 0x48, ISO_WRITE_PRE_BYTE_VALUE_60, 0x00, 0x00,WRITE_DATA_LEN_BYTE_VALUE_60 };
static NDS_BYTE    WriteData_PRE_BYTE_VALUE_60[]= { 1,2,3,4,0x60,5,6,7,8};                /* data to write                */
static NDS_BYTE    WriteCmd_Data_PRE_BYTE_VALUE_60[] = { 0x48, ISO_WRITE_PRE_BYTE_VALUE_60, 0x00, 0x00,WRITE_DATA_LEN_BYTE_VALUE_60,1,2,3,4,0x60,5,6,7,8}; 

#define ISO_READ_BYTE_VALUE_60       0x74                                                           /* command to write data to smart card          */
static NDS_BYTE    Read_Data_BYTE_VALUE_60[]= { 1,2,3,4,0x60,5,6,7,8,0x90};                /* data to read                */
static NDS_BYTE    ReadCmd_Data_BYTE_VALUE_60[] = { 0x48, ISO_READ_BYTE_VALUE_60, 0x00, 0x00,WRITE_DATA_LEN_BYTE_VALUE_60}; 

static NDS_BYTE    WriteCmd_Data[] = {0x48,ISO_WRITE, 0x00, 0x00,WRITE_DATA_LEN,0,0,0,0,0,0,0,0,0};

static NDS_BYTE TxRxData[]={ 0x60, 0x01 ,0x02 ,0x03 ,0x04 ,0x05 ,0x06 ,0x07 ,0x08 ,0x09 ,0x0A ,0x0B ,0x0C ,0x0D ,0x0E,0x0F,
						     0x10, 0x11 ,0x12 ,0x13 ,0x14 ,0x15 ,0x16 ,0x17 ,0x18 ,0x19 ,0x1A ,0x1B ,0x1C ,0x1D ,0x1E,0x1F,
							 0x20, 0x21 ,0x22 ,0x23 ,0x24 ,0x25 ,0x26 ,0x27 ,0x28 ,0x29 ,0x2A ,0x2B ,0x2C ,0x2D ,0x2E,0x2F,
							 0x30, 0x31 ,0x32 ,0x33 ,0x34 ,0x35 ,0x36 ,0x37 ,0x38 ,0x39 ,0x3A ,0x3B ,0x3C ,0x3D ,0x3E,0x3F,
							 0x40, 0x41 ,0x42 ,0x43 ,0x44 ,0x45 ,0x46 ,0x47 ,0x48 ,0x49 ,0x4A ,0x4B ,0x4C ,0x4D ,0x4E,0x4F,
							 0x50, 0x51 ,0x52 ,0x53 ,0x54 ,0x55 ,0x56 ,0x57 ,0x58 ,0x59 ,0x5A ,0x5B ,0x5C ,0x5D ,0x5E,0x5F,
							 0x60, 0x61 ,0x62 ,0x63 ,0x64 ,0x65 ,0x66 ,0x67 ,0x68 ,0x69 ,0x6A ,0x6B ,0x6C ,0x6D ,0x6E,0x6F,
							 0x70, 0x71 ,0x72 ,0x73 ,0x74 ,0x75 ,0x76 ,0x77 ,0x78 ,0x79 ,0x7A ,0x7B ,0x7C ,0x7D ,0x7E,0x7F,
							 0x80, 0x81 ,0x82 ,0x83 ,0x84 ,0x85 ,0x86 ,0x87 ,0x88 ,0x89 ,0x8A ,0x8B ,0x8C ,0x8D ,0x8E,0x8F,
							 0x90, 0x91 ,0x92 ,0x93 ,0x94 ,0x95 ,0x96 ,0x97 ,0x98 ,0x99 ,0x9A ,0x9B ,0x9C ,0x9D ,0x9E,0x9F,
							 0xA0, 0xA1 ,0xA2 ,0xA3 ,0xA4 ,0xA5 ,0xA6 ,0xA7 ,0xA8 ,0xA9 ,0xAA ,0xAB ,0xAC ,0xAD ,0xAE,0xAF,
							 0xB0, 0xB1 ,0xB2 ,0xB3 ,0xB4 ,0xB5 ,0xB6 ,0xB7 ,0xB8 ,0xB9 ,0xBA ,0xBB ,0xBC ,0xBD ,0xBE,0xBF,
							 0xC0, 0xC1 ,0xC2 ,0xC3 ,0xC4 ,0xC5 ,0xC6 ,0xC7 ,0xC8 ,0xC9 ,0xCA ,0xCB ,0xCC ,0xCD ,0xCE,0xCF,
							 0xD0, 0xD1 ,0xD2 ,0xD3 ,0xD4 ,0xD5 ,0xD6 ,0xD7 ,0xD8 ,0xD9 ,0xDA ,0xDB ,0xDC ,0xDD ,0xDE,0xDF,
							 0xE0, 0xE1 ,0xE2 ,0xE3 ,0xE4 ,0xE5 ,0xE6 ,0xE7 ,0xE8 ,0xE9 ,0xEA ,0xEB ,0xEC ,0xED ,0xEE,0xEF,
							 0xF0, 0xF1 ,0xF2 ,0xF3 ,0xF4 ,0xF5 ,0xF6 ,0xF7 ,0xF8 ,0xF9 ,0xFA ,0xFB ,0xFC ,0xFD ,0xFE
						};

/*
**  ISO read data command
*/
/* data to read */

static NDS_BYTE ReadData[]=
{0, 0, 0, 0, 0x0b, 8, 0, 0 ,0, 0, 0,  0,  0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 8};


#define ISO_READ                        0x58                                                            /* command to read data from smart card         */
#define READ_DATA_LEN sizeof (ReadData)

static NDS_BYTE    ReadCmd[]= { 0x48, ISO_READ, 0x00, 0x00, READ_DATA_LEN };
#define READ_CMD_LEN    sizeof (ReadCmd)

#define ISO_READ_2                      0x80                                                        /* command to read data from smart card         */
#define READ_DATA_LEN_2   0 
static NDS_BYTE    ReadCmd_2[]= { 0x48, ISO_READ_2, 0x00, 0x00, READ_DATA_LEN_2};

#define ISO_READ_3                      0x80                                                           /* command to read data from smart card         */
#define READ_DATA_LEN_3   1
static NDS_BYTE    ReadCmd_3[]= { 0x48, ISO_READ_3, 0x00, 0x00, READ_DATA_LEN_3};

#define ISO_READ_4                      0x80                                                            /* command to read data from smart card         */
#define READ_DATA_LEN_4   0xff
static NDS_BYTE    ReadCmd_4[]= { 0x48, ISO_READ_4, 0x00, 0x00, READ_DATA_LEN_4};

#define ISO_READ_9                      0x34                                                            /* command to read data from smart card         */
#define READ_DATA_LEN_9  8
static NDS_BYTE    ReadCmd_9[]= { 0x48, ISO_READ_9, 0x64, 0x04, READ_DATA_LEN_9};

#define ISO_READ_10                      0x34                                                            /* command to read data from smart card         */
#define READ_DATA_LEN_10  8
static NDS_BYTE    ReadCmd_10[]= { 0x48, ISO_READ_10, 0x00, 4, READ_DATA_LEN_10};

#define ISO_READ_PARITY   0x7a                                                            /* command to read data from smart card         */
#define READ_DATA_LEN_PARITY   1
static NDS_BYTE    ReadCmd_PARITY[]= { 0x48, ISO_READ_PARITY, 0, 5, READ_DATA_LEN_PARITY};


static NDS_BYTE prn_buf[512];
static NDS_ULONG  i,j;
extern BKNI_EventHandle	RcvSCSem;


static NDS_ULONG CardInsertedCounter=0, CardRemovedCounter=0;
#define FALSE NSK2HDX_FAIL
#define TRUE NSK2HDX_OK
#define NDS_STATUS32 NDS_STATUS

#define DebugPrint printf
#define Sleep BKNI_Sleep

int waitForSCInserting(int timer)
{
	/*ResetEvent(RcvSCSem);
	*/
	sprintf(prn_buf,"Waiting for smart card inserting...");
	DebugPrint(prn_buf);

	if(BKNI_WaitForEvent(RcvSCSem, timer*1000) != BERR_SUCCESS) {
		return FALSE;
	}
	return TRUE;
}

void DoSCReset(void)
{
	/* local data; */
	NDS_STATUS32	status;
	NDS_BYTE		Param;
	NDS_BYTE		GuardTime;
	NDS_BYTE		atr_len;
	NDS_BYTE		first_history_byte;
	NDS_ULONG		card_presence;
	NSK2HDX_UARTCONFIGURATION conf;

	for(i=0; i<100; i++ ) 
		buffer[i] = 0xaa;
  
    if ( NSK2HDX_CheckCardPresence (smartcard_id,&card_presence) != NSK2HDX_OK) 
        {
		sprintf((char *)prn_buf, "CA-DRV. error in the return status of CardPresence()\n");
		DebugPrint(prn_buf);
		return;

	} else {
		switch(card_presence) {

			case NSK2HDX_CARD_INSERTED: 
				sprintf((char *)prn_buf, "CA-DRV. card is inserted\n");
				DebugPrint(prn_buf);
				break;

			case NSK2HDX_CARD_REMOVED  :
				sprintf((char *)prn_buf, "CA-DRV. card is not inserted\n");
				DebugPrint(prn_buf);
				break;
		}	
	}

	/* NSK2HDX_SetVccLevel(1,NSK2HDX_VCC_5V); */		   
	
if ( (card_test_num != 21) && 
     (card_test_num != 33) &&
     (card_test_num != 42) &&
     (card_test_num != 50) &&
     (card_test_num != 60) ) 
{
    NSK2HDX_SetVcc(smartcard_id,NSK2HDX_VCC_OFF);
	NSK2HDX_SetVcc(smartcard_id,NSK2HDX_VCC_ON);
}
	status = NSK2HDX_WarmResetCard(smartcard_id, buffer,&atr_len,&first_history_byte);
	Sleep(250);

	sprintf((char *)prn_buf, "CA-DRV. ATR =\n");
	DebugPrint(prn_buf);
	for (i = 0, j = 0; i < atr_len; ++i) {
		j += sprintf((char *)(prn_buf + j), " %02.2x", buffer[i]);
	}
	printf(prn_buf);
	switch (card_test_num)
	{
	case 1:
    case 11:
    case 14:
    case 17:
    case 19:
    case 20:
    case 60:
	case 76: if ( (atr_len != RESET_DATA_LEN) || 
				 (memcmp(&buffer[0],&ResetData[0],RESET_DATA_LEN-2) != 0) ){
				  sprintf((char *)prn_buf, "CA-DRV.  ATR Data is wrong. Failed\n");
			      DebugPrint(prn_buf);
			 }
			 else
				 {sprintf((char *)prn_buf, "CA-DRV.  PASSED\n");
				  DebugPrint(prn_buf);
			 }
			 break;

	case 15:
	case 87: if ( (atr_len == RESET_DATA_LEN) && 
				 (memcmp(&buffer[0],&ResetData[0],RESET_DATA_LEN) == 0) )
			{sprintf((char *)prn_buf, "CA-DRV.  PASSED\n");
			DebugPrint(prn_buf);}

			else
			{sprintf((char *)prn_buf, "CA-DRV.  Failed\n");
			DebugPrint(prn_buf);}
		break;
	case 21: if ( (atr_len == RESET_DATA_LEN) && 
				 (memcmp(&buffer[0],&ResetData_9600[0],RESET_DATA_LEN) == 0) )
			{sprintf((char *)prn_buf, "CA-DRV.  PASSED\n");
			DebugPrint(prn_buf);}
			else
			{sprintf((char *)prn_buf, "CA-DRV.  Failed\n");
			DebugPrint(prn_buf);}
			break;
	case 33: if ( (atr_len == RESET_DATA_LEN) && 
				 (memcmp(&buffer[0],&ResetData_19200[0],RESET_DATA_LEN) == 0) )
			{sprintf((char *)prn_buf, "CA-DRV.  PASSED\n");
			DebugPrint(prn_buf);}
			else
			{sprintf((char *)prn_buf, "CA-DRV.  Failed\n");
			DebugPrint(prn_buf);}
			break;
	case 42: if ( (atr_len == RESET_DATA_LEN) && 
				 (memcmp(&buffer[0],&ResetData_76k[0],RESET_DATA_LEN) == 0) )
			{sprintf((char *)prn_buf, "CA-DRV.  PASSED\n");
			DebugPrint(prn_buf);}
			else
			{sprintf((char *)prn_buf, "CA-DRV.  Failed\n");
			DebugPrint(prn_buf);}
			break;
	case 50: if ( (atr_len == RESET_DATA_LEN) && 
				 (memcmp(&buffer[0],&ResetData_153k[0],RESET_DATA_LEN) == 0) )
			{sprintf((char *)prn_buf, "CA-DRV.  PASSED\n");
			DebugPrint(prn_buf);}
			else
			{sprintf((char *)prn_buf, "CA-DRV.  Failed\n");
			DebugPrint(prn_buf);}
			break;
	case 80: if ( (atr_len == RESET_DATA_LEN) && 
				 (memcmp(&buffer[0],&ResetData_ta1_32[0],3) == 0) )
			{sprintf((char *)prn_buf, "CA-DRV.  PASSED\n");
			DebugPrint(prn_buf);}
			else
			{sprintf((char *)prn_buf, "Wrong Smart Card is inserted\n");
			DebugPrint(prn_buf);}
			break;
	case 81: if ( (atr_len == RESET_DATA_LEN) && 
				 (memcmp(&buffer[0],&ResetData_ta1_52[0],3) == 0) )
			{sprintf((char *)prn_buf, "CA-DRV.  PASSED\n");
			DebugPrint(prn_buf);}
			else
			{sprintf((char *)prn_buf, "Wrong Smart Card is inserted\n");
			DebugPrint(prn_buf);}
			break;
	}               
					  
	Param = buffer[2]; 
    GuardTime = buffer[4];
	
	status = NSK2HDX_GetUartParams (smartcard_id, &conf);
	if (status != NSK2HDX_OK) {
		sprintf((char *)prn_buf, "CA-DRV. Error getting Uart parameters\n");
		DebugPrint(prn_buf);
	}

} 

 void ReadPrint(NDS_BYTE *ReadArray,int ReadLen)
 {
		   sprintf((char *)prn_buf, "CA-DRV. SEND :\n");
     	    DebugPrint(prn_buf);

			for (i = 0,j=0; i < READ_CMD_LEN; ++i)
		  {j+= sprintf((char *)(prn_buf+ j), "%02.2x", ReadArray[i]);}
		  DebugPrint(prn_buf);

 		  sprintf((char *)prn_buf, "\nData Received : no. of bytes = %d ",from_card_len );
		  DebugPrint(prn_buf);

			if (from_card_len > 0)
			{
				for (i = 0,j=0; i < from_card_len; ++i)
				{
					j+= sprintf((char *)(prn_buf +j), " %02.2x", buffer[i]);
					if (!((i + 1) %16))
					{
						DebugPrint(prn_buf);
						j = 0;
					}
				}
				if (j > 0)
				{
					DebugPrint(prn_buf);
				}
			}


		    if  ( from_card_len == (ReadLen +2 )) 
			{sprintf((char *)prn_buf, "PASSED\n");
			DebugPrint(prn_buf);}
			else
			{sprintf((char *)prn_buf, "Failed\n");
			DebugPrint(prn_buf);}
 }

void WritePrint (NDS_BYTE *WriteArray1,NDS_BYTE *WriteArray2,int WriteLen)
{

		 sprintf((char *)prn_buf, "SEND:\n");
			DebugPrint(prn_buf);
          for (i = 0,j=0; i < WRITE_CMD_LEN; ++i)
		  {j+= sprintf((char *)(prn_buf +j), "%02.2x", WriteArray1[i]);}
		  DebugPrint(prn_buf);

		  for (i = 0,j=0; i < WriteLen; ++i)
		  {
				j+= sprintf((char *)(prn_buf +j), " %02.2x", WriteArray2[i]);
				if (!((i + 1) %16))
				{
					DebugPrint(prn_buf);
					j = 0;
				}
			}
			if (j > 0)
			{
				DebugPrint(prn_buf);
			}

		 sprintf((char *)prn_buf, "\nData Received : no. of bytes = %d",from_card_len);
			DebugPrint(prn_buf);
		  for (i = 0,j=0; i < from_card_len; ++i)
		  {
				j+= sprintf((char *)(prn_buf +j), " %02.2x", buffer[i]);
				if (!((i + 1) %16))
				{
					DebugPrint(prn_buf);
					j = 0;
				}
			}
			if (j > 0)
			{
				DebugPrint(prn_buf);
			}

		  if (( from_card_len == 2 ) && (buffer[0] == 0x90)  )
			{sprintf((char *)prn_buf, "PASSED\n");
			DebugPrint(prn_buf);}
			else
			{sprintf((char *)prn_buf, "Failed\n");
			DebugPrint(prn_buf);}

}

 void DoSCRead1(void)
{
  /* local data; */
	NDS_STATUS32 status;

	sprintf((char *)prn_buf, "READ Command with variable length\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));
	/* Send the Read command , expect Ack as reply; */

	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd,5,buffer,&from_card_len,0,150);

	if (status != NSK2HDX_OK)
		DebugPrint("NSK2HDX_CardIoCommand failed (%d)", status);

	ReadPrint (ReadCmd,READ_DATA_LEN);
}

void DoSCRead2(void)
{
  /* local data; */
	NDS_STATUS32 status;

	sprintf((char *)prn_buf, "READ command with len = 0\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));

	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_2,5,buffer,&from_card_len,0,150);
	ReadPrint (ReadCmd_2,READ_DATA_LEN_2);      
}

void DoSCRead3(void)
{
  /* local data; */
	NDS_STATUS32 status;

	sprintf((char *)prn_buf, "READ command with len = 1\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));
	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_3,5,buffer,&from_card_len,0,150);
	ReadPrint (ReadCmd_3,READ_DATA_LEN_3);      

}

void DoSCRead4(void)
{
  /* local data; */
	NDS_STATUS32 status;

	sprintf((char *)prn_buf, "READ command with len = 255\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));
	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_4,5,buffer,&from_card_len,0,150);
	ReadPrint (ReadCmd_4,READ_DATA_LEN_4);      
}

void DoSCRWriteReadBuf(void)
{
  /* local data; */
	NDS_BYTE  status = NSK2HDX_OK;
	NDS_BYTE Writedata[260];
	NDS_BYTE idenFlag=1;

	sprintf((char *)prn_buf, "send command with len = 255\n");
	DebugPrint(prn_buf);

	memset(buffer,0,sizeof(buffer));

	memset(Writedata,0,sizeof(Writedata));
	memcpy(&Writedata[0],WriteCmd_5,5);
	memcpy(&Writedata[5],TxRxData,255);

	from_card_len = READ_DATA_LEN_4 +2;

	status = NSK2HDX_CardIoCommand (smartcard_id,Writedata,260,buffer,&from_card_len,1,150);
	/*WritePrint (Writedata,TxRxData, WRITE_DATA_LEN_5);
*/
	sprintf((char *)prn_buf, "READ data from buffer with len = 255\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));
	from_card_len = READ_DATA_LEN_5 +2;
	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_5,5,buffer,&from_card_len,0,150);
    sprintf((char *)prn_buf, "CA-DRV. SEND :\n");
    DebugPrint(prn_buf);

	for (i = 0,j=0; i < READ_CMD_LEN; ++i){
		  j+= sprintf((char *)(prn_buf+ j), "%02.2x", ReadCmd_5[i]);
	}
	DebugPrint(prn_buf);
 
	sprintf((char *)prn_buf, "\nData Received : no. of bytes = %d ",from_card_len );
	DebugPrint(prn_buf);

	if (from_card_len > 0){
				
		for (i = 0,j=0; i < from_card_len; ++i){
			j+= sprintf((char *)(prn_buf +j), " %02.2x", buffer[i]);
			if (!((i + 1) %16)){
				DebugPrint(prn_buf);
				j = 0;
			}
		}
		if (j > 0){
			DebugPrint(prn_buf);
		}
	}
    
	for (i = 0,j=0; i < READ_DATA_LEN_5; ++i){
		if(buffer[i] != TxRxData[i]){
			idenFlag = 0;
			sprintf((char *)prn_buf, "\nData Received is incorect, Unexpected value in buffer at byte = %d,received - 0x%02X, expected 0x%02X\n", i+1,buffer[i],TxRxData[i] );
			DebugPrint(prn_buf);
		}
	}
	if ( from_card_len == (READ_DATA_LEN_5 +2 ) && (idenFlag == 1) ) {
	    sprintf((char *)prn_buf, "PASSED\n");
	    DebugPrint(prn_buf);
	}
	else{
		sprintf((char *)prn_buf, "Failed\n");
		DebugPrint(prn_buf);
	}
	
}

void DoSCConfigTA1(NDS_UBYTE configure_TA1)
{
	/*
	**  local data
	*/
	
	NDS_BYTE  status = NSK2HDX_OK;
    static NDS_BYTE Writedata[25];
	from_card_len = WRITE_BR_LEN +2;

	sprintf((char *)prn_buf, "configure the card to required Baud rate\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));
    memset(Writedata,0,sizeof(Writedata));
    memcpy(&Writedata[0],WriteCmd_BR,5);

	


	switch (configure_TA1) {
		case CONFIGURE_BR_9K:   memcpy(&Writedata[5],&ResetData_9600[0],WRITE_BR_LEN);		break;
		case CONFIGURE_BR_19K:  memcpy(&Writedata[5],ResetData_19200,WRITE_BR_LEN);			break;
		case CONFIGURE_BR_38K:  memcpy(&Writedata[5],&ResetData[0],WRITE_BR_LEN);			break;
		case CONFIGURE_BR_76K:  memcpy(&Writedata[5],&ResetData_76k[0],WRITE_BR_LEN);		break;
		case CONFIGURE_BR_153K: memcpy(&Writedata[5],&ResetData_153k[0],WRITE_BR_LEN);		break;
		case CONFIGURE_CLK_32K:	memcpy(&Writedata[5],&ResetData_ta1_32[0],WRITE_BR_LEN);	break;
		case CONFIGURE_CLK_52K:	memcpy(&Writedata[5],&ResetData_ta1_52[0],WRITE_BR_LEN);	break;
		default:                memcpy(&Writedata[5],&ResetData_9600[0],WRITE_BR_LEN);		break;
	}
	
/*
	memcpy(&Writedata[5],&ResetData[0],WRITE_BR_LEN);

*/

	status = NSK2HDX_CardIoCommand (smartcard_id,Writedata,WRITE_BR_LEN +5 ,buffer,&from_card_len,1,150);
	
	WritePrint (WriteCmd_BR,&Writedata[5],WRITE_BR_LEN);

	
}


void DoSCConfigFC(NDS_UBYTE configure_fc)
{
	/*
	**  local data
	*/
	NDS_BYTE  status = NSK2HDX_OK;
    NDS_BYTE Writedata[6];

	sprintf((char *)prn_buf, "configure the card to required Flow control time\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));

    memset(Writedata,0,sizeof(Writedata));
	switch (configure_fc) {
      
		case CONFIGURE_NO_FC:      memcpy(&Writedata[0],WriteCmd_Data_NO_FC,6);       break;
		case CONFIGURE_FC_100USEC: memcpy(&Writedata[0],WriteCmd_Data_FC_100Usec,6);  break;
		case CONFIGURE_FC_1MSEC:   memcpy(&Writedata[0],WriteCmd_Data_FC_1Msec,6);  break;
		case CONFIGURE_FC_25MSEC:  memcpy(&Writedata[0],WriteCmd_Data_FC_25Msec,6);  break;
		default:                   memcpy(&Writedata[0],WriteCmd_Data_NO_FC,6);       break;
   }

	status = NSK2HDX_CardIoCommand (smartcard_id,Writedata,sizeof(WriteCmd_Data_FC_100Usec ),buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_FC_TIME,&Writedata[5],sizeof(WriteCmd_Data_FC_100Usec ));
}

void DoSCWrite1(void)
{
	/*
	**  local data
	*/
	NDS_BYTE  status = NSK2HDX_OK;

	sprintf((char *)prn_buf, "send command with variable length\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));

	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_Data,14,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_Data,WriteData, WRITE_DATA_LEN);

}

void DoSCWrite2(void)
{
    /*
    **  local data
    */
	NDS_STATUS32  status = NSK2HDX_OK;
	/*NDS_ULONG  i;    */
	sprintf((char *)prn_buf, "send command with len =0\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));

	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_2,5,buffer,&from_card_len,1,150);

	sprintf((char *)prn_buf, "SEND:\n");
	DebugPrint(prn_buf);
	for (i = 0,j=0; i < WRITE_CMD_LEN; ++i){
		j+=sprintf((char *)(prn_buf +j), " %02.2x ", WriteCmd_2[i]);}
		DebugPrint(prn_buf);

	

	sprintf((char *)prn_buf, "\nData Received\n");
	DebugPrint(prn_buf);
	for (i = 0,j=0; i < from_card_len; ++i){
		j+=sprintf((char *)(prn_buf +j), " %02.2x", buffer[i]);}
		DebugPrint(prn_buf);
	

	if  (( from_card_len == 2 ) && (buffer[0] == 0x90) && (buffer[1]== 0) )
	{sprintf((char *)prn_buf, "PASSED\n");
	DebugPrint(prn_buf);}
	else
	{sprintf((char *)prn_buf, "Failed\n");
	DebugPrint(prn_buf);}


			 
}

void DoSCWrite3(void)
{
    /*
    **  local data
    */
	NDS_STATUS32  status = NSK2HDX_OK;

	sprintf((char *)prn_buf, "send command with len =1 \n");
	DebugPrint(prn_buf);

	memset(buffer,0,sizeof(buffer));

	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_Data_3,6,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_Data_3,WriteData_3, WRITE_DATA_LEN_3);
}


void DoSCWrite4(void)
{
    /*
    **  local data
    */
	NDS_BYTE  status = NSK2HDX_OK;
	NDS_BYTE WriteCmd_data_4[260];

	sprintf((char *)prn_buf, "send command with len =255\n");
	DebugPrint(prn_buf);

	memset(buffer,0,sizeof(buffer));
	memset(WriteCmd_data_4,0,sizeof(WriteCmd_data_4));

	memcpy(WriteCmd_data_4,WriteCmd_4,5);

	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_data_4,260,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_data_4,WriteData_4, WRITE_DATA_LEN_4);
}


void DoSCRead5(void)
{
  /* local data; */
	NDS_STATUS32 status;
  from_card_len = READ_DATA_LEN_5 +2;

	sprintf((char *)prn_buf, "send command Timing II\n");
	DebugPrint(prn_buf);

	memset(buffer,0,sizeof(buffer));

	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_5,5,buffer,&from_card_len,0,150);
	ReadPrint (ReadCmd_5,READ_DATA_LEN_5);      
 
}

void DoSCRead6(void)
{
	/* local data; */
	NDS_STATUS32 status;

	sprintf((char *)prn_buf, "send command Timing III\n");
	DebugPrint(prn_buf);

	memset(buffer,0,sizeof(buffer));
	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_6,5,buffer,&from_card_len,0,150);
	ReadPrint (ReadCmd_6,READ_DATA_LEN_6);      

}

void DoSCWrite6(void)
{
    /*
    **  local data
    */
	NDS_BYTE  status = NSK2HDX_OK;

	sprintf((char *)prn_buf, "send command Timing IV\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));

	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_6,5,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_6,WriteData_6, WRITE_DATA_LEN_6);
   
}

void DoSCRead7(void)
{
	/* local data; */
	NDS_STATUS32 status;

	sprintf((char *)prn_buf, "Read command TIMING V\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));
	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_7,5,buffer,&from_card_len,0,150);
	ReadPrint (ReadCmd_7,READ_DATA_LEN_7);      

}


void DoSCLongWait(void)
{
	/* local data; */
	NDS_STATUS32 status;


	sprintf((char *)prn_buf, "Read command with long wait time (~1 sec)\n");
	DebugPrint(prn_buf);



	memset(buffer,0,sizeof(buffer));
	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_9,5,buffer,&from_card_len,0,150);
	ReadPrint (ReadCmd_9,READ_DATA_LEN_9);      
}

void DoSCTIMEOUT(void)
{
	/* local data; */
	NDS_STATUS32 status;

	sprintf((char *)prn_buf, "READ command -Timeout\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));
	/* Send the Read command , expect Ack as reply; */

	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_10,5,buffer,&from_card_len,0,150);
	ReadPrint (ReadCmd_10,READ_DATA_LEN_10);      

	/*Anyway  Reset */
	card_test_num = 1;
	DoSCReset();
}

void DoSCParity(void)
{
	/* local data; */
	NDS_STATUS32 status;

	sprintf((char *)prn_buf, "CA DRV. Special command  with bad parity\n");
	DebugPrint(prn_buf);
	memset(buffer,0,sizeof(buffer));

	status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_PARITY,5,buffer,&from_card_len,0,150);
	ReadPrint (ReadCmd_PARITY,READ_DATA_LEN_PARITY);      
}


void DoSCPreNULL(void)
{
    /*
    **  local data
    */
	NDS_BYTE  status = NSK2HDX_OK;

	/*sprintf((char *)prn_buf, "CA DRV. Send command pre Null\n");
	printf(prn_buf);
*/
	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_Data_PRE_NULL,18,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_Data_PRE_NULL,WriteData_PRE_NULL, WRITE_DATA_LEN_PRE_NULL);
    
}

void DoSCPreNULL_FF(void)
{
    /*
    **  local data
    */
	NDS_BYTE  status = NSK2HDX_OK;

	/*sprintf((char *)prn_buf, "CA DRV. Send command pre Null\n");
	printf(prn_buf);
*/
	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_Data_PRE_NULL_FF,18,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_Data_PRE_NULL,WriteData_PRE_NULL_FF, WRITE_DATA_LEN_PRE_NULL);
    
}



void DoSCNULL(void)
{
    /*
    **  local data
    */
	NDS_BYTE  status = NSK2HDX_OK;

	sprintf((char *)prn_buf, "CA DRV. Send command with NULL bytes\n");
	DebugPrint(prn_buf);
	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_NULL,7,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_NULL, WriteData_NULL, WRITE_DATA_LEN_NULL);


}

void DoSCPreNULLSW1(void)
{
    /*
    **  local data
    */
	NDS_BYTE    status = NSK2HDX_OK;

	sprintf((char *)prn_buf, "CA DRV. Send command for pre null SW1\n");
	DebugPrint(prn_buf);
	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_Data_PRE_NULL_SW1,18,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_Data_PRE_NULL_SW1,WriteData_PRE_NULL_SW1, WRITE_DATA_LEN_PRE_NULL_SW1);
}

void DoSCNULLSW1(void)
{
    /*
    **  local data
    */
	NDS_BYTE    status = NSK2HDX_OK;

	sprintf((char *)prn_buf, "CA DRV. Send command with NULL bytes before SW1\n");
	DebugPrint(prn_buf);
	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_NULL_SW1,7,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_NULL_SW1, WriteData_NULL_SW1, WRITE_DATA_LEN_NULL_SW1);
}

void DoSCPRECOMPLEMENT(void)
{
    /*
    **  local data
    */
	int  status = NSK2HDX_OK;

	/*sprintf((char *)prn_buf, "CA DRV. Send pre command with complement procedure byte\n");
	printf(prn_buf);
*/
	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_Data_PRE_COMPLEMENT,18,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_Data_PRE_COMPLEMENT,WriteData_PRE_COMPLEMENT, WRITE_DATA_LEN_PRE_COMPLEMENT);
  
}

void DoSCCOMPLEMENT(void)
{
    /*
    **  local data
    */
    int  status = NSK2HDX_OK;

 	sprintf((char *)prn_buf, "CA DRV. Send command with complement procedure byte\n");
	DebugPrint(prn_buf);
	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_COMPLEMENT,7,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_COMPLEMENT, WriteData_COMPLEMENT, WRITE_DATA_LEN_COMPLEMENT);
  
}

void DoSCBYTE60(void)
{
    /*
    **  local data
    */
    int  status = NSK2HDX_OK;

 	sprintf((char *)prn_buf, "CA DRV. Send command with byte value of 0x60 which is not null byte\n");
	DebugPrint(prn_buf);
	status = NSK2HDX_CardIoCommand (smartcard_id,WriteCmd_Data_PRE_BYTE_VALUE_60,14,buffer,&from_card_len,1,150);
	WritePrint (WriteCmd_PRE_BYTE_VALUE_60, WriteData_PRE_BYTE_VALUE_60,WRITE_DATA_LEN_BYTE_VALUE_60);

    status = NSK2HDX_CardIoCommand (smartcard_id,ReadCmd_Data_BYTE_VALUE_60,5,buffer,&from_card_len,0,150);
    ReadPrint (ReadCmd_Data_BYTE_VALUE_60,WRITE_DATA_LEN_BYTE_VALUE_60);      

}

void DoSCSetUartCMD(NDS_UBYTE pin_mask)
{
    /*
    **  local data
    */
    NDS_STATUS32 status = NSK2HDX_OK;

	status = NSK2HDX_SetUartCommand (smartcard_id,pin_mask);

}


void DoSCNULL1(void){
	DoSCPreNULL();
	DoSCNULL();
}

void DoSCNULL2(void){
	DoSCPreNULLSW1();
	DoSCNULLSW1();
}

void DoSCComplement(void){
	DoSCPRECOMPLEMENT();
	DoSCCOMPLEMENT();
}



void DoCASmartCardTest01(void) 
{

	sprintf((char *)prn_buf, "UART Test1\n");
    DebugPrint(prn_buf);
    card_test_num = 1;

	DoSCReset();
}

void DoCASmartCardTest02(void) 
{
    sprintf((char *)prn_buf, "UART Test2\n");
    DebugPrint(prn_buf);
    card_test_num = 2;
    DoSCRead1();
}

void DoCASmartCardTest03(void) 
{
    sprintf((char *)prn_buf, "UART Test3\n");
    DebugPrint(prn_buf);
    card_test_num = 3;
    DoSCRead3();
}

void DoCASmartCardTest04(void) 
{
    sprintf((char *)prn_buf, "UART Test4\n");
    DebugPrint(prn_buf);
    card_test_num = 4;
    DoSCRead4();
}

void DoCASmartCardTest05(void) 
{
    sprintf((char *)prn_buf, "UART Test5\n");
    DebugPrint(prn_buf);
    card_test_num = 5;
    DoSCWrite1();
}

void DoCASmartCardTest06(void) 
{
    sprintf((char *)prn_buf, "UART Test6\n");
    DebugPrint(prn_buf);
    card_test_num = 6;
    DoSCWrite2();
}

void DoCASmartCardTest07(void) 
{
    sprintf((char *)prn_buf, "UART Test7\n");
    DebugPrint(prn_buf);
    card_test_num = 7;
    DoSCWrite3();
}

void DoCASmartCardTest08(void) 
{
    sprintf((char *)prn_buf, "UART Test8\n");
    DebugPrint(prn_buf);
    card_test_num = 8;
    DoSCWrite4();
}

void DoCASmartCardTest09(void) 
{
    sprintf((char *)prn_buf, "UART Test9\n");
    DebugPrint(prn_buf);    
    card_test_num = 9;
    DoSCRWriteReadBuf();
}

void DoCASmartCardTest10(void) 
{
    sprintf((char *)prn_buf, "UART Test10\n");
    DebugPrint(prn_buf);
    card_test_num = 10;
    DoSCLongWait();
}

void DoCASmartCardTest11(void) 
{
    sprintf((char *)prn_buf, "UART Test11\n");
    DebugPrint(prn_buf);
    card_test_num = 11;
    DoSCTIMEOUT();
}

void DoCASmartCardTest12(void) 
{

}

void DoCASmartCardTest13(void) 
{

}

void DoCASmartCardTest14(void) 
{
    card_test_num = 14;
    DoSCReset();
    DoSCConfigFC(CONFIGURE_FC_100USEC);
    sprintf((char *)prn_buf, "UART Test14 configure f.c. to 100usec\n");
    DebugPrint(prn_buf);

}

void DoCASmartCardTest15(void) 
{
    /*  send cmd=4c */
    sprintf((char *)prn_buf, "UART Test15\n");
    DebugPrint(prn_buf);
    card_test_num = 15;
    DoSCWrite1();

}

void DoCASmartCardTest16(void) 
{
    /* send cmd=40 len ff */
    sprintf((char *)prn_buf, "UART Test16\n");
    DebugPrint(prn_buf);
    card_test_num = 16;
    DoSCWrite4();	
}

void DoCASmartCardTest17(void) 
{
	/* make  f.c. to 1msec + send command 4c*/

	card_test_num = 17;
	DoSCReset();
	
	DoSCConfigFC(CONFIGURE_FC_1MSEC);
	sprintf((char *)prn_buf, "UART Test17  configure f.c. to 1 msec\n");
	DebugPrint(prn_buf);

	DoSCWrite1();
}

void DoCASmartCardTest18(void) 
{
/*  send cmd=40 len 0x78(120 ) */
    sprintf((char *)prn_buf, "UART Test18\n");
    DebugPrint(prn_buf);
	card_test_num = 18;
    DoSCWrite4();	 	
}

void DoCASmartCardTest19(void) 
{
/* make f.c to 25msec + send cmd=4c */

    /* make  f.c. to 25 msec */
    card_test_num = 19;
  
    DoSCReset();
    DoSCConfigFC(CONFIGURE_FC_25MSEC);
    DoSCWrite1();
    
    sprintf((char *)prn_buf, "UART Test19 configure f.c. to 25msec\n");
    DebugPrint(prn_buf);
    
}

void DoCASmartCardTest20(void) 
{
/* make card with  no f.c.  and reset */
    DoSCConfigFC(CONFIGURE_NO_FC);
    card_test_num = 20;
    DoSCReset();
    sprintf((char *)prn_buf, "UART Test20 configure to no f.c\n");
    DebugPrint(prn_buf);
 
}

void DoCASmartCardTest21(void) 
{
    sprintf((char *)prn_buf, "UART Test21 configure Baud rate to be 9K\n");
    DebugPrint(prn_buf);
    card_test_num = 1;
    DoSCReset();
    card_test_num = 21;
    DoSCConfigTA1(CONFIGURE_BR_9K);

    DoSCReset();
  
}

void DoCASmartCardTest22(void) 
{
    sprintf((char *)prn_buf, "UART Test22\n");
    DebugPrint(prn_buf);
    DoSCRead1();
}

void DoCASmartCardTest23(void) 
{
    sprintf((char *)prn_buf, "UART Test23\n");
    DebugPrint(prn_buf);
    DoSCRead2();
}

void DoCASmartCardTest24(void) 
{
    sprintf((char *)prn_buf, "UART Test24\n");
    DebugPrint(prn_buf);
    DoSCRead3();
}

void DoCASmartCardTest25(void) 
{
    sprintf((char *)prn_buf, "UART Test25\n");
    DebugPrint(prn_buf);
    DoSCWrite1();
}

void DoCASmartCardTest26(void) 
{
    sprintf((char *)prn_buf, "UART Test26\n");
    DebugPrint(prn_buf);
    DoSCWrite4();
}

void DoCASmartCardTest27(void) 
{

}

void DoCASmartCardTest28(void) 
{

}

void DoCASmartCardTest29(void) 
{

}

void DoCASmartCardTest30(void) 
{

}

void DoCASmartCardTest31(void) 
{

}

void DoCASmartCardTest32(void) 
{

}

void DoCASmartCardTest33(void) 
{
    sprintf((char *)prn_buf, "UART Test33 configure Baud rate to be 19K\n");
    DebugPrint(prn_buf);
    card_test_num = 1;
    DoSCReset();
    card_test_num = 33;
    DoSCConfigTA1(CONFIGURE_BR_19K);
    DoSCReset();

}

void DoCASmartCardTest34(void) 
{
    sprintf((char *)prn_buf, "UART Test34\n");
    DebugPrint(prn_buf);
    DoSCRead1();

}

void DoCASmartCardTest35(void) 
{
    sprintf((char *)prn_buf, "UART Test35\n");
    DebugPrint(prn_buf);
    DoSCRead2();
}

void DoCASmartCardTest36(void) 
{
    sprintf((char *)prn_buf, "UART Test36\n");
    DebugPrint(prn_buf);
    DoSCRead3();
}

void DoCASmartCardTest37(void) 
{
    sprintf((char *)prn_buf, "UART Test37\n");
    DebugPrint(prn_buf);
    DoSCWrite1();
}

void DoCASmartCardTest38(void) 
{
    sprintf((char *)prn_buf, "UART Test38\n");
    DebugPrint(prn_buf);
    DoSCWrite4();
}

void DoCASmartCardTest39(void) 
{

}

void DoCASmartCardTest40(void) 
{

}

void DoCASmartCardTest41(void) 
{

}

void DoCASmartCardTest42(void) 
{
    sprintf((char *)prn_buf, "UART Test42 configure Baud rate to be 76K\n");
    DebugPrint(prn_buf);
    card_test_num = 1;
    DoSCReset();
    card_test_num = 42;
    DoSCConfigTA1(CONFIGURE_BR_76K);
    DoSCReset();


}

void DoCASmartCardTest43(void) 
{
    sprintf((char *)prn_buf, "UART Test43\n");
    DebugPrint(prn_buf);
    DoSCRead1();
}

void DoCASmartCardTest44(void) 
{
    sprintf((char *)prn_buf, "UART Test44\n");
    DebugPrint(prn_buf);
    DoSCRead2();
}

void DoCASmartCardTest45(void) 
{
    sprintf((char *)prn_buf, "UART Test45\n");
    DebugPrint(prn_buf);
    DoSCRead3();
}

void DoCASmartCardTest46(void) 
{
    sprintf((char *)prn_buf, "UART Test46\n");
    DebugPrint(prn_buf);
    DoSCWrite1();
}

void DoCASmartCardTest47(void) 
{
    sprintf((char *)prn_buf, "UART Test47\n");
    DebugPrint(prn_buf);
    DoSCWrite4();
}

void DoCASmartCardTest48(void) 
{

}

void DoCASmartCardTest49(void) 
{

}

void DoCASmartCardTest50(void) 
{
    sprintf((char *)prn_buf, "UART Test50 configure Baud rate to be 153K\n");
    DebugPrint(prn_buf);
    card_test_num = 42;
    DoSCReset();
    card_test_num = 50;
    DoSCConfigTA1(CONFIGURE_BR_153K);
    DoSCReset();
}

void DoCASmartCardTest51(void) 
{
    sprintf((char *)prn_buf, "UART Test51\n");
    DebugPrint(prn_buf);
    DoSCRead1();
}

void DoCASmartCardTest52(void) 
{
    sprintf((char *)prn_buf, "UART Test52\n");
    DebugPrint(prn_buf);
    DoSCRead2();
}

void DoCASmartCardTest53(void) 
{
    sprintf((char *)prn_buf, "UART Test53\n");
    DebugPrint(prn_buf);
    DoSCRead3();
}

void DoCASmartCardTest54(void) 
{
    sprintf((char *)prn_buf, "UART Test54\n");
    DebugPrint(prn_buf);
    DoSCWrite1();
}

void DoCASmartCardTest55(void) 
{
    sprintf((char *)prn_buf, "UART Test55\n");
    DebugPrint(prn_buf);
    DoSCWrite4();
}

void DoCASmartCardTest56(void) 
{

}

void DoCASmartCardTest57(void) 
{

}

void DoCASmartCardTest58(void) 
{

}

void DoCASmartCardTest59(void) 
{

} 

void DoCASmartCardTest60(void) 
{
    
    sprintf((char *)prn_buf, "UART Test87 configure Baud rate to be 38K\n");
    DebugPrint(prn_buf);
    card_test_num = 50;
    DoSCReset();
    card_test_num = 60;
    DoSCConfigTA1(CONFIGURE_BR_38K);
    DoSCReset(); 
}
    
void DoCASmartCardTest61(void) 
{
    sprintf((char *)prn_buf, "UART Test61\n");
    DebugPrint(prn_buf);
    DoSCParity();
}
    
void DoCASmartCardTest62(void) 
{
    sprintf((char *)prn_buf, "UART Test62\n");
    DebugPrint(prn_buf);
    DoSCPreNULL();
    DoSCNULL();
    
}
    
void DoCASmartCardTest63(void) 
{
    sprintf((char *)prn_buf, "UART Test63\n");
    DebugPrint(prn_buf);
    DoSCPreNULLSW1();
    DoSCNULLSW1();
    
}
    
void DoCASmartCardTest64(void) 
{
    sprintf((char *)prn_buf, "UART Test64\n");
    DebugPrint(prn_buf);
    DoSCPreNULL_FF();
    DoSCNULL();
}
    
void DoCASmartCardTest65(void) 
{
    sprintf((char *)prn_buf, "UART Test65\n");
    DebugPrint(prn_buf);
    DoSCPRECOMPLEMENT();
    DoSCCOMPLEMENT();
    
}
    
void DoCASmartCardTest66(void) 
{
    sprintf((char *)prn_buf, "UART Test66 \n");
    DebugPrint(prn_buf);
    DoSCBYTE60();
}


void DoCASmartCardTest67(void) 
{

}

void DoCASmartCardTest68(void) 
{

}

void DoCASmartCardTest69(void) 
{

}

void DoCASmartCardTest70(void) 
{

}

void DoCASmartCardTest71(void) 
{

}

void DoCASmartCardTest72(void) 
{

}

void DoCASmartCardTest73(void) 
{

}

void DoCASmartCardTest74(void) 
{

}

void DoCASmartCardTest75(void) 
{

}

void DoCASmartCardTest76(void) 
{
    sprintf((char *)prn_buf, "UART Test60 using scr3.38K\n");
    DebugPrint(prn_buf);
    card_test_num = 76;
    DoSCReset();

}

void DoCASmartCardTest77(void) 
{

}

void DoCASmartCardTest78(void) 
{

}

void DoCASmartCardTest79(void) 
{

}

void DoCASmartCardTest80(void) 
{
    sprintf((char *)prn_buf, "UART Test80 configure clock rate to be 6.75Mhz\n");
    DebugPrint(prn_buf);
    card_test_num = 1;
    DoSCReset();
    card_test_num = 80;
    DoSCConfigTA1(CONFIGURE_CLK_32K);
    DoSCReset();
 
}

void DoCASmartCardTest81(void) 
{
    sprintf((char *)prn_buf, "UART Test81 configure clock rate to be 6.75Mhz\n");
    DebugPrint(prn_buf);
    card_test_num = 1;
   /* DoSCReset();*/
    card_test_num = 81;
	DoSCConfigTA1(CONFIGURE_CLK_52K);
    DoSCReset();
}

void DoCASmartCardTest82(void) 
{
    /* Configure b.r. back to 38K */
    card_test_num = 1;
    DoSCReset();
    card_test_num = 82;
    DoSCConfigTA1(CONFIGURE_BR_38K);

	DoSCReset();
    
    NSK2HDX_SetVccLevel(smartcard_id,NSK2HDX_VCC_3V);
    sprintf((char *)prn_buf, "UART Test82  3V->5V\n");
	
    DebugPrint(prn_buf);
    card_test_num = 82;
    DoSCReset();

	Sleep(3000);

	NSK2HDX_SetVccLevel(smartcard_id,NSK2HDX_VCC_5V);
    DoSCReset();

}

void DoCASmartCardTest83(void) 
{
    NSK2HDX_SetVccLevel(smartcard_id,NSK2HDX_VCC_5V);
    sprintf((char *)prn_buf, "UART Test83  5V-> 3V\n");
    DebugPrint(prn_buf);
    card_test_num = 83;
    DoSCReset();
    Sleep(3000);
    NSK2HDX_SetVccLevel(smartcard_id,NSK2HDX_VCC_3V);
    DoSCReset();

}

void DoCASmartCardTest84(void) 
{

}

void DoCASmartCardTest85(void) 
{
	int i=10;

    sprintf((char *)prn_buf, "UART Test85 - Please remove & insert card 10 times randomaly\n");
    DebugPrint( prn_buf);
    card_test_num = 85;
    DoSCReset();
	
	while (i--) {
	
		waitForSCInserting(10);
		DoCASmartCardTest01();
		DoCASmartCardTest08();

		Sleep(100);
	}
}

void DoCASmartCardTest86(void) 
{
	int i=120;

    sprintf((char *)prn_buf, "UART Test86 - use the emulator for I/0 through C4\n");
    DebugPrint( prn_buf);
    card_test_num = 86;
    DoSCSetUartCMD(NSK2HDX_UART_COMMAND_IO_C4_ON);
    DoSCReset();

    while (i--) {
          DoCASmartCardTest01();
          DoCASmartCardTest08();
	
		Sleep(500);
    }

}

void DoCASmartCardTest87(void) 
{
	int i=120;

    sprintf((char *)prn_buf, "UART Test87 - use the emulator for I/0 through C8\n");
    DebugPrint( prn_buf);
    card_test_num = 87;

    DoSCSetUartCMD(NSK2HDX_UART_COMMAND_IO_C8_ON);
    DoSCReset();

    while (i--) {
        DoCASmartCardTest01();
        DoCASmartCardTest08();

		Sleep(500);
    } 
    
}

void DoCASmartCardTest88(void) 
{
	int i=60;

    sprintf((char *)prn_buf, "UART Test88 - use the emulator for I/0 through C7; toggling C4\n");
    DebugPrint( prn_buf);
    card_test_num = 88;

    DoSCSetUartCMD(NSK2HDX_UART_COMMAND_IO_C7_ON);
    DoSCReset();
    
	while (i--) {
        DoSCSetUartCMD(NSK2HDX_UART_COMMAND_C4_ON);
        DoCASmartCardTest01();
        DoCASmartCardTest08();
		Sleep(500);
        DoSCSetUartCMD(~(NSK2HDX_UART_COMMAND_C4_ON));
		Sleep(500);
    } 
   
}
void DoCASmartCardTest89(void) 
{
	int i=60;

    sprintf((char *)prn_buf, "UART Test89 - use the emulator for I/0 through C7; toggling C8\n");
    DebugPrint( prn_buf);
    card_test_num = 88;

    DoSCSetUartCMD(NSK2HDX_UART_COMMAND_IO_C7_ON);
    DoSCReset();
    
	while (i--) {
        DoSCSetUartCMD(NSK2HDX_UART_COMMAND_C8_ON);
        DoCASmartCardTest01();
        DoCASmartCardTest08();
		Sleep(500);
        DoSCSetUartCMD(~(NSK2HDX_UART_COMMAND_C8_ON));
		Sleep(500);
    } 
   
}
void DoCASmartCardTest90(void) 
{
    
}
void DoCASmartCardTest91(void) 
{
    
}
void DoCASmartCardTest92(void) 
{
    
}
void DoCASmartCardTest93(void) 
{
    
}
void DoCASmartCardTest94(void) 
{

}
void DoCASmartCardTest95(void) 
{

}

void DoCASmartCardTest96(void) 
{

}

void DoCASmartCardTest97(void) 
{

}

void DoCASmartCardTest98(void) 
{

}

void DoCASmartCardTest99(void) 
{

}

void DoCASmartCardTest100(void) 
{

}
void DoSC1(void)
{
    /* scr3 card  */
	DoCASmartCardTest01(); 
	DoCASmartCardTest02(); 
	DoCASmartCardTest03(); 
	DoCASmartCardTest04(); 
	DoCASmartCardTest05(); 
	DoCASmartCardTest06(); 
	DoCASmartCardTest07(); 
	DoCASmartCardTest08(); 
	DoCASmartCardTest09(); 
	DoCASmartCardTest10(); 
	DoCASmartCardTest11(); 

 
}

void DoSC2(void)
{
    /* Scr3.fc */
   	DoCASmartCardTest14(); 	
	DoCASmartCardTest15(); 	
	DoCASmartCardTest16(); 	
	DoCASmartCardTest17(); 	
	DoCASmartCardTest18(); 	
	DoCASmartCardTest19(); 	
	DoCASmartCardTest20(); 	
}


void DoSC3(void)
{
    /* 9600 */
	DoCASmartCardTest21(); 	
	DoCASmartCardTest22(); 	
	DoCASmartCardTest23(); 	
	DoCASmartCardTest24(); 	
	DoCASmartCardTest25(); 	
	DoCASmartCardTest26(); 	
}

void DoSC4(void)
{
    /* 19200 */
	DoCASmartCardTest33(); 	
	DoCASmartCardTest34(); 	
	DoCASmartCardTest35(); 	
	DoCASmartCardTest36(); 	
	DoCASmartCardTest37(); 	
	DoCASmartCardTest38(); 	

}

void DoSC5(void)
{
    /* card 76k */
	DoCASmartCardTest42(); 	
	DoCASmartCardTest43(); 	
	DoCASmartCardTest44(); 	
	DoCASmartCardTest45(); 	
	DoCASmartCardTest46(); 	
	DoCASmartCardTest47(); 	

}


void DoSC6(void)
{
    /* card 153k */
	DoCASmartCardTest50(); 	
	DoCASmartCardTest51(); 	
	DoCASmartCardTest52(); 	
	DoCASmartCardTest53(); 	
	DoCASmartCardTest54(); 	
	DoCASmartCardTest55(); 	
}

void DoSC7(void)
{
   	DoCASmartCardTest60(); 	
	DoCASmartCardTest61(); 	
	DoCASmartCardTest62(); 	
	DoCASmartCardTest63(); 	
	DoCASmartCardTest64(); 	
	DoCASmartCardTest65();
	DoCASmartCardTest66();
}
void DoSC8(void)
{
    /* card Ta1_52 */
	 	sprintf((char *)prn_buf, "Test 61\n");
		DebugPrint(prn_buf);
		card_test_num = 61;
        DoSCReset();
}

void DoSCTest(int arg)
{
    
	int i;
	sprintf((char *)prn_buf, "Sctest doing %d iterations... ",arg);
	DebugPrint(prn_buf);

    DoSCReset(); /* only 1 reset */
    for (i=0;i<arg;i++)
    {
	 	sprintf((char *)prn_buf, "Loop %d doing reset... ",i);
		DebugPrint(prn_buf);
        DoSCRead1();
        DoSCWrite1();
    } 
}

void DoSC9(void)
{
  sprintf((char *)prn_buf, "Test 72\n");
  DebugPrint(prn_buf);
  DoSCTest(10);
}


void DoSC10(void)
{
  sprintf((char *)prn_buf, "Test 76\n");
  DebugPrint(prn_buf);
  DoSCReset();
  DoSCRead1();
}

void DoSC11(void)
{
  sprintf((char *)prn_buf, "Test 87\n");
  DebugPrint(prn_buf);
  card_test_num = 87;
  DoSCReset();
  sprintf((char *)prn_buf, "Test 88\n");
  DebugPrint(prn_buf);
  DoSCParity();
  sprintf((char *)prn_buf, "Test 89\n");
  DebugPrint(prn_buf);
  DoSCPreNULL();
  DoSCNULL();
  sprintf((char *)prn_buf, "Test 90\n");
  DebugPrint(prn_buf);
  DoSCPreNULLSW1();
  DoSCNULLSW1();
  sprintf((char *)prn_buf, "Test 91\n");
  DebugPrint(prn_buf);
  DoSCPRECOMPLEMENT();
  DoSCCOMPLEMENT();
}

void HARM_SetScreaderHwInfo(NDS_ULONG *screader_ids, NDS_ULONG number_of_screaders)
{

}

void HARM_SetEmmHwInfo(NDS_ULONG num_emm_buffers)
{

}

void HARM_SetEcmHwInfo(NDS_ULONG num_ecm_buffers)
{

}

void HARM_CardInserted(NDS_ULONG screader_id)
{
	DebugPrint("NSK2HDX_CARD_INSERTED\n");

/*	NDS_OS_ReleaseSemaphore(RcvSCSem);*/
	BKNI_SetEvent(RcvSCSem);

	CardInsertedCounter++;
}

void HARM_CardRemoved(NDS_ULONG screader_id)
{
	DebugPrint("NSK2HDX_CARD_REMOVED\n");
	CardRemovedCounter++;
}

void HARM_CardError(NDS_ULONG screader_id)
{

}
