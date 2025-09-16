/*****************************************************************************\
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/  

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* project include files */
#include "xtvtypes.h"
#include "xporting.h"
#include "xtvhd.h"
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"
#include "nds_ATA_Wrapper.h"
#include "xtvfs_ATA_Wrapper_low.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("nds_ATA_Wrapper.c",XFS)


/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define ATA_WRITE_UNC_EXT	0x45 /* Write pseudo uncorrectable error */

#define ATA_SMART			0xB0 /* self-monitoring and reporting */

/* ATA SMART opcode */
#define SMART_READ_DATA			0xD0
#define SMART_READ_THRESHOLDS	0xD1
#define SMART_AUTOSAVE			0xD2
#define SMART_SAVE				0xD3
#define SMART_IMMEDIATE_OFFLINE	0xD4
#define SMART_READ_LOG_SECTOR	0xD5
#define SMART_WRITE_LOG_SECTOR	0xD6
#define SMART_WRITE_THRESHOLDS	0xD7
#define SMART_ENABLE			0xD8
#define SMART_DISABLE			0xD9
#define SMART_STATUS			0xDA
#define SMART_AUTO_OFFLINE		0xDB

/* Value used in TF4 & TF5 executing SMART commands */
#define SMART_LCYL			0x4F
#define SMART_HCYL			0xC2

/* Value used for SMART_IMMEDIATE_OFFLINE commands */
#define SMART_SHORT_DST_CAPTIVE		0x81
#define SMART_SHORT_DST_INTERRUPTIVE	0x1
#define SMART_ABORT_DST				0x7f


/* Value used for SMART collection status byte (byte 262) */
#define DST_COLLECTION_STATUS_NEVER_STARTED 0
#define DST_COLLECTION_STATUS_FINISHED 2
#define DST_COLLECTION_STATUS_IN_PROGRESS 3

/* SCT opcodes */
#define ATA_SCT_WRITE_SUB_CMD 0xD6
#define ATA_SCT_READ_SUB_CMD 0xD5
#define ATA_SCT_SUB_CMD_PAGE 0xE0
#define ATA_SCT_SUB_DATA_PAGE 0xE1

/* ATA commands code attributes */
#define ATA_OPCODE_NORETRY 1
#define ATA_OPCODE_LONG 2

#define HDD_BLOCK_SIZE 512

/* internal flags */
#define ATA_FLAGS_USE_LBA               (0x100)

/* ============== ATA Identify related constatns ============== */
#define ATA_IDENTIFY_SIZE (512)

/* All offsets are in words, all length definitions are in bytes */

/* SCT support word in Identify */
#define ATA_IDENT_SCT_OFFSET 206
#define ATA_SCT_SUP 0x01
#define ATA_SCT_LONG_ACCESS 0x02
#define ATA_SCT_SEG_ACCESS 0x04
#define ATA_SCT_ERR_CONTROL 0x08
#define ATA_SCT_FEATURE_CONTROL 0x10
#define ATA_SCT_DATA_TABLES 0x20

/* Identify command locations and lengths */
#define MODEL_STR_OFFSET    (27)
#define MODEL_STR_LENGTH    (40)
#define SERIAL_STR_OFFSET    (10)
#define SERIAL_STR_LENGTH    (20)
#define FW_STR_OFFSET    (23)
#define FW_STR_LENGTH    (8)

#define  ATA_IDENT_SEC_PER_TRACK_OFFSET 6
#define  ATA_IDENT_TOTAL_LBA_L_OFFSET 100
#define  ATA_IDENT_TOTAL_LBA_M_OFFSET 102
#define  ATA_IDENT_LOG_PHYS_OFFSET 106
#define  ATA_IDENT_BLK_SIZE_OFFSET 117
#define  ATA_IDENT_FEAT_SUP_3_OFFSET 119
#define  ATA_IDENT_FEAT_SUP_3_UNC 0x4

/* ============== END ATA Identify related constatns ============== */

#define IDENTIFY_STAT_NOT_READY 0
#define IDENTIFY_STAT_READY 1
#define IDENTIFY_STAT_IN_PROGRESS 2

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* to be deleted */
unsigned long s_ecc_count;
unsigned long s_ecc_interval;
unsigned long s_ecc_offset;
unsigned long s_ecc_start_offset;
/* END to be deleted */


static unsigned char s_ECC_len_SCT = 8;
static unsigned char s_ECC_UNC = 0;
static int s_identify_valid = IDENTIFY_STAT_NOT_READY;
static char s_identify_buffer[HDD_BLOCK_SIZE];
static char s_data_buff[HDD_BLOCK_SIZE*2];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

XSTATUS ATA_BadSectorSCT(int driveno, XI64 *lba,unsigned char long_cmd_ECC_len);
XSTATUS  ATA_BadSectorUNC(int driveno, XI64 *lba);
void complement_block(char *data, int len);
void ATA_store_ulong(char *arg, unsigned long v);
void ATA_store_ushort(char *arg, unsigned short v);
unsigned long ATA_get_ulong(unsigned char *address);
unsigned short ATA_get_ushort(unsigned char *address);
void lba2ATAregs(XHDDLOW_ATA_CMD *pATA, XI64 *lba, unsigned long bc);
void ATAregs2lba(XHDDLOW_ATA_CMD *pATA, XI64 *lba);
void GetIdentifyStr(char *s, XUSHORT *InqBuf, unsigned int InqBufSize);
void PrintMoreIdentifyData(char * pIDbuf);
static void PrintStreamingErrors(XHDDLOW_ATA_CMD *pATA_Cmd);
static void PrintATAErrorss(XHDDLOW_ATA_CMD *pATA_Cmd);
void ReportCapabilitiesWord82(XULONG val);
void ReportCapabilitiesWord83(XULONG val);
void ReportCapabilitiesWord84(XULONG val);
void ReportCapabilitiesWord106(XULONG val);
void ReportCapabilitiesWord119(XULONG val);
void ReportCapabilitiesWord120(XULONG val);
void ReportMinorRevision(XULONG val);
XSTATUS InsertBadsectorsToRecording(char *dirName);
int XtvSpoilEnumcb(char *path,xtvfsStatusObject *pstat);
void fill_sector(unsigned long lba, char fill_data_pattern);
void SetECCLength(char * pModelStr);
void PrtATAErrors(XHDDLOW_ATA_CMD *pATA_Cmd); 
XSTATUS XHddTools_ECC_Long(int driveno, unsigned long lba, unsigned  char long_cmd_ECC_len);
void PrintLogPhysInfo( short * pIDbuf);

static void SetIdentifyReadyFlag(int val);
static int CheckSetBusyIdentifyReadyFlag(void);
static void checkBadSectorAddressBug(XI64* bad_sector_lba,  XI64 * start_lba, unsigned long count);
static void fixBadSectorAddressBug(XI64* lba_to_fix,  XI64 * correct_lba, XI64 * result);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================
General comment to function in this file
1. Decoding of ATA information is done according to ATA7.
===========================================================================*/

XSTATUS NAW_GetIdent(MSD_DEVICE_ID msd_dev_id, char * buffer)
{
	XDEBUG_DEFINE_FUNC(NAW_GetIdent)
	XSTATUS status = X_ERROR;
	unsigned long tmp;
	int identify_ready_stat;
	XI64 xlba;

	XI64SetLong(&xlba, 0, 0);
	/* Get the current value of Identify status, and set value to IDENTIFY_STAT_IN_PROGRESS until processing will end  */
	identify_ready_stat = CheckSetBusyIdentifyReadyFlag();
	XERR_CHECK_RAISE_S(identify_ready_stat != IDENTIFY_STAT_IN_PROGRESS, status, XSTATUS_IN_USE); 	
	if (identify_ready_stat == IDENTIFY_STAT_NOT_READY) {
		status = ATA_PIO_RdWr(msd_dev_id, s_identify_buffer, &xlba, 1, F_ATA_FLAGS_DATA_IN_CMD, ATA_IDENTIFY);
		XERR_GO_S(XSTATUS_OK == status);
		SetIdentifyReadyFlag(IDENTIFY_STAT_READY);
		tmp = ATA_get_ushort((unsigned char *)(s_identify_buffer + ATA_IDENT_SCT_OFFSET*2));
		s_ECC_len_SCT = 0;
		if (tmp & ATA_SCT_SUP) {
			if (tmp & ATA_SCT_LONG_ACCESS) {
				XDEBUG_LOW_REPORT_0(0u, "SCT long access is supported\n");
				s_ECC_len_SCT = 8;	/* default value and indication that SCT long is supported */
			}
		}
		tmp = ATA_get_ushort((unsigned char *)(s_identify_buffer + ATA_IDENT_FEAT_SUP_3_OFFSET*2));
		s_ECC_UNC = 0;
		if (tmp & ATA_IDENT_FEAT_SUP_3_UNC) {
			XDEBUG_LOW_REPORT_0(0u, "Write UNC is supported\n");
			s_ECC_UNC = 1;	/* default value and indication that SCT long is supported */
		}
		
	}
	else {
		/* ready, need to reset flag back to ready state from in progress state */
		SetIdentifyReadyFlag(IDENTIFY_STAT_READY);
	}
	
	if (buffer != NULL) {
		memcpy(buffer, s_identify_buffer,ATA_IDENTIFY_SIZE);
	}
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
		return status;
}


XSTATUS NAW_CreateBadSector(MSD_DEVICE_ID msd_dev_id, XI64 *lba)
{
	XDEBUG_DEFINE_FUNC(NAW_CreateBadSector)
	XSTATUS status = X_ERROR;

	if (s_identify_valid == IDENTIFY_STAT_NOT_READY) {
		status = NAW_GetIdent(msd_dev_id, NULL);
		XERR_GO_S(XSTATUS_OK == status);
	}
	if (s_ECC_UNC) {
		printf("NAW_CreateBadSector: call ATA_BadSectorUNC \n");
		status = ATA_BadSectorUNC(msd_dev_id, lba);
		XERR_GO_S(XSTATUS_OK == status);
	}
	else {
		printf("NAW_CreateBadSector: call ATA_BadSectorSCT \n");
		XERR_CHECK_RAISE(0 != s_ECC_len_SCT, status, XSTATUS_NOT_AVAILABLE);
		status = ATA_BadSectorSCT(msd_dev_id, lba,s_ECC_len_SCT);
		XERR_GO_S(XSTATUS_OK == status);
	}

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
		return status;
}

void NAW_GetDiskNumBlocks(MSD_DEVICE_ID msd_dev_id, XI64 *numNlocks)
{
	unsigned long low;
	long high;
	
	low = ATA_get_ulong((unsigned char *)(s_identify_buffer + ATA_IDENT_TOTAL_LBA_L_OFFSET*2));
	high = (long)ATA_get_ulong((unsigned char *)(s_identify_buffer + ATA_IDENT_TOTAL_LBA_M_OFFSET*2));
	XI64SetLong(numNlocks, high, low);
	return;	
}

int NAW_GetDiskBlockSize(MSD_DEVICE_ID msd_dev_id)
{
	return 2 * ATA_get_ushort((unsigned char *)(s_identify_buffer + ATA_IDENT_BLK_SIZE_OFFSET*2));
}

int NAW_get_spt_from_disk(MSD_DEVICE_ID msd_dev_id)
{
	char buf[512];
	int res = -1;
	XDEBUG_DEFINE_FUNC(NAW_get_spt_from_disk)
	XSTATUS status;
	XI64 xlba;

	XI64SetLong(&xlba, 0, 0);
	/* Get the current value of Identify status, and set value to IDENTIFY_STAT_IN_PROGRESS until processing will end  */
	status = ATA_PIO_RdWr(msd_dev_id, buf, &xlba, 1, F_ATA_FLAGS_DATA_IN_CMD, ATA_IDENTIFY);
	XERR_GO_S(XSTATUS_OK == status);
	res = ATA_get_ushort((unsigned char *)(buf + ATA_IDENT_SEC_PER_TRACK_OFFSET*2));
XDEBUG_EXIT_POINT
	return res;
}

/*===========================================================================*/
/* bad sector creation functions */
/*===========================================================================*/

/* the following definition are just for documentation purposes  */
/*
typedef struct _ATA_SCT_LONG_CMD
{
	unsigned short ActionCode;
	unsigned short FunctionCode;
	unsigned long   Lba;
	unsigned long   LbaExt;
} ATA_SCT_LONG_CMD;

typedef struct _ATA_SCT_STAT
{
	unsigned short FormatVersion;
	unsigned short SCTVersion;
	unsigned short SCTSpec;
	unsigned short StatFlagsL;
	unsigned short StatFlagsM;
	unsigned short DrvStat;	 actualy 1 byte + 3 spare 
	unsigned short rsv0;
	unsigned short ExtStatCode;
	unsigned short ActionCode;
	unsigned short FunctionCode;
	unsigned char	rsv1[20];
	unsigned long   Lba;
	unsigned long   LbaExt;
	unsigned char	rsv2[152];
	unsigned char	HDATemp;
	unsigned char	rsv3;
	unsigned char	MaxTemp;
	unsigned char	rsv4;
	unsigned char	LifeMaxTemp;
} ATA_SCT_STAT;
*/

/*
    in CQ506161 read long was remove. in the first place read long was used as part of creating bad sector 
    with 2'complement algoritem in order to enable repair but the repair option was not used / tested.
    in order to support creating bad sector with USB connection we remove read log (it failed with Siget bridge).
*/
XSTATUS  ATA_BadSectorSCT(int driveno, XI64 *lba,unsigned char long_cmd_ECC_len)
{
	XDEBUG_DEFINE_FUNC(ATA_BadSectorSCT)
	XSTATUS status = X_ERROR;
	char* data = s_data_buff;
	char* cmd = s_identify_buffer;
	unsigned long low;
	long high;
	XERR_CHECK_RAISE_S(long_cmd_ECC_len >= 2, status, XTVFS_E_ARGUMENT); 	

    /* write long via SCT */

    /* prepare data that wil be written to the requested sector and it ECC.
       it set with garbage. */
	memset(data,0,512);
	memset(data + 512,1,512);
	/* prepare command parameters */
	memset(cmd,0,20);
	ATA_store_ushort(&cmd[0],1);  /* long access */
	ATA_store_ushort(&cmd[2],2);  /* write */
	XI64GetLong(lba,&high, &low);
	ATA_store_ulong(&cmd[4],low);
	ATA_store_ulong(&cmd[8],high);
    XDEBUG_LOW_REPORT_0(0u,"send SCT command (write long)");
	status = ATA_EXEC_SMART(driveno,cmd, F_ATA_FLAGS_DATA_OUT_CMD, ATA_SCT_WRITE_SUB_CMD,1,ATA_SCT_SUB_CMD_PAGE);
	XERR_GO_S(XSTATUS_OK == status);
    XDEBUG_LOW_REPORT_0(0u,"send command's data");
	status = ATA_EXEC_SMART(driveno,data, F_ATA_FLAGS_DATA_OUT_CMD, ATA_SCT_WRITE_SUB_CMD,2,ATA_SCT_SUB_DATA_PAGE);
	XERR_GO_S(XSTATUS_OK == status);
    XDEBUG_LOW_REPORT_0(0u,"get status");
	status = ATA_EXEC_SMART(driveno,cmd, F_ATA_FLAGS_DATA_IN_CMD, ATA_SCT_READ_SUB_CMD,1,ATA_SCT_SUB_CMD_PAGE);
	XERR_GO_S(XSTATUS_OK == status);
	if ((cmd[14] != 0)||(cmd[15] != 0))
	{
		XDEBUG_ERROR_2(0u, " read status = %2.2x%2.2x\n", cmd[15], cmd[14]);
		status = X_ERROR;
		XERR_GO_S(XSTATUS_OK == status);
	}
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
		return status;
}

XSTATUS  ATA_BadSectorUNC(int driveno, XI64 *lba)
{
	XDEBUG_DEFINE_FUNC(ATA_BadSectorUNC)
	XSTATUS status = X_ERROR;

	XDEBUG_LOW_REPORT_2(0u, "Enter: dev=%d, lba=%s", driveno, XI64ToChar(lba));

	status = ATA_PIO_RdWr(driveno, NULL, lba, 1, F_ATA_FLAGS_DATA_NONE | F_ATA_FLAGS_48BIT_CMD, ATA_WRITE_UNC_EXT);
	XERR_GO_S(XSTATUS_OK == status);

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
		return status;
}

/* spilt lba address to ATA registers */
void lba2ATAregs(XHDDLOW_ATA_CMD *pATA, XI64 *lba, unsigned long bc)
{
	unsigned long low, tmp;
	long high;
	
	XI64GetLong(lba,&high, &low);
	tmp = low;
	pATA->pATARegs->Sector =  (unsigned char)(tmp & 0xff);
	tmp >>= 8;
	pATA->pATARegs->CylinderLow =   (unsigned char)(tmp & 0xff);
	tmp >>= 8;
	pATA->pATARegs->CylinderHigh =    (unsigned char)(tmp & 0xff);
	tmp >>= 8;

	pATA->pATARegs->SectorCount  = (unsigned char)(bc & 0xff);
	
	if (pATA->ata_cmd_mode & F_ATA_FLAGS_48BIT_CMD) {
		pATA->pATARegsExt->Sector =  (unsigned char)(tmp & 0xff);
		tmp = high;
		pATA->pATARegsExt->CylinderLow = (unsigned char)(tmp & 0xff); 
		tmp >>= 8;
		pATA->pATARegsExt->CylinderHigh = (unsigned char)(tmp & 0xff);
		tmp = bc>>8;
		pATA->pATARegsExt->SectorCount  = (unsigned char)(tmp & 0xff);
		pATA->pATARegs->Head    |= 0x60;   /*LBA mode (bit 6 = 1)  */
	}
	else {
		pATA->pATARegs->Head |= (unsigned char) (tmp & 0xf);
		pATA->pATARegsExt = NULL;
		pATA->pATARegs->SectorCount  = (unsigned char)bc;
		/* always assume lba mode */
		pATA->pATARegs->Head    |= 0x60;   /*LBA mode (bit 6 = 1)  */
	}
}

/* gather lba address from ATA registers  */
void ATAregs2lba(XHDDLOW_ATA_CMD *pATA, XI64 *lba)
{
	unsigned long low;
	long high;
	
	if (pATA->ata_cmd_mode & F_ATA_FLAGS_48BIT_CMD) {
		high = pATA->pATARegsExt->CylinderHigh;
		high <<= 8;
		high += pATA->pATARegsExt->CylinderLow;
		low = pATA->pATARegsExt->Sector;
		low <<= 8;
	}
	else {
		high = 0;
		low = pATA->pATARegs->Head & 0xf;
		low <<= 8;
	}
	low += (unsigned long)pATA->pATARegs->CylinderHigh;
	low <<= 8;
	low += (unsigned long)pATA->pATARegs->CylinderLow;
	low <<= 8;
	low += (unsigned long)pATA->pATARegs->Sector;

	XI64SetLong(lba, high, low);
	
}

/*===========================================================================*/
/* endianless assinment functions */
/* SCT requires littile endian presentation in commnad block */
/* The following routines will insert little endain representation no matter what is CPU endianness */
/*===========================================================================*/
void ATA_store_ulong(char *arg, unsigned long v) {
	unsigned char *address = (unsigned char *)arg;
	address[0] = (unsigned char) (v & 0xFF)         ;
	address[1] = (unsigned char) ((v >> 8) & 0xFF)  ;
    address[2] = (unsigned char) ((v >> 16) & 0xFF) ;
	address[3] = (unsigned char) ((v >> 24) & 0xFF) ;
}

void ATA_store_ushort(char *arg, unsigned short v) {
	unsigned char *address = (unsigned char *)arg;
	address[0] = (unsigned char) (v & 0xFF);
	address[1] = (unsigned char) ((v >> 8) & 0xFF);
}

unsigned long ATA_get_ulong(unsigned char *address) {
	unsigned long v;
	v = (unsigned long)address[3];
	v <<=8;
	v += (unsigned long)address[2]; 
	v <<=8;
	v += (unsigned long)address[1]; 
	v <<=8;
	v += (unsigned long)address[0]; 
	return (v);
}

unsigned short ATA_get_ushort(unsigned char *address) {
	unsigned short v;
	v = (unsigned short)address[1]; 
	v <<=8;
	v += (unsigned short)address[0]; 
	return (v);
}

void complement_block(char *data, int len)
{
	int i;
	long * ptr;
	
	if (len%4) {
		for (i=0;i<len;i++) {
			data[i] = ~data[i];
		}
	}
	else {
		for (i=0;i<len;i += 4) {
			ptr = (long *)(&data[i]);
			*ptr = ~*ptr;
		}
	}
}

/*********************************/
/* functions to assist with Identify command */ 
/*********************************/

/*===========================================================================*/
XSTATUS NAW_PrintIdent(MSD_DEVICE_ID msd_dev_id)
{
	XDEBUG_DEFINE_FUNC(NAW_PrintIdent)
	XSTATUS status = X_ERROR;

	char ModelStr   [MODEL_STR_LENGTH + 1];
	char FirmwareStr[FW_STR_LENGTH + 1];
	char SerialStr  [SERIAL_STR_LENGTH + 1];
	XUSHORT *pBuf;

	if (s_identify_valid == IDENTIFY_STAT_NOT_READY) {
		status = NAW_GetIdent(msd_dev_id, NULL);
		XERR_GO_S(XSTATUS_OK == status);
	}

	pBuf = (XUSHORT *)s_identify_buffer;
	GetIdentifyStr(ModelStr,   pBuf + MODEL_STR_OFFSET, MODEL_STR_LENGTH/2);
	GetIdentifyStr(FirmwareStr, pBuf + FW_STR_OFFSET, FW_STR_LENGTH/2);
	GetIdentifyStr(SerialStr,  pBuf + SERIAL_STR_OFFSET, SERIAL_STR_LENGTH/2);
	printf("\nModel:       %s\n", ModelStr);
	printf("Firmware:     %s\n", FirmwareStr);
	printf("Seriel number: %s\n\n", SerialStr);
	PrintMoreIdentifyData((char *)pBuf);
	PrintLogPhysInfo(( short *)pBuf);
	printf("\nSeriel number: %s\n\n", SerialStr);
	
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
		return status;
}

void PrintLogPhysInfo( short * pIDbuf)
{
	if (pIDbuf[ATA_IDENT_LOG_PHYS_OFFSET] & 0x1000) {
		printf ("#################################################\n");
		printf ("####     Sector size is bigger than 512      ####\n");
		printf ("#################################################\n");
	}
	if (pIDbuf[ATA_IDENT_LOG_PHYS_OFFSET] & 0x2000) {
		printf ("\n#################################################\n");
		printf (  "####   Physical Sector size is %d bytes    ####\n", 512 * (1<< (pIDbuf[ATA_IDENT_LOG_PHYS_OFFSET] & 0x7)) );
		printf (  "#################################################\n\n");
	}
}

/* Decoding of ATA information is done according to ATA7 */

/* GetIdentifyStr: this function extracts string from ATA Identify data */
/* The strings are not arranged in regular order and need to be decoded */
void GetIdentifyStr(char *s, XUSHORT *InqBuf, unsigned int InqBufSize)
{
  char *p  = (char *)InqBuf;
  char *p1 = s;
  unsigned int i,l;
  
	/* Get the charcters in the correct order */ 
	/* Need to change order between each couple of characters */ 
	for ( i = 0; i < InqBufSize; ++i) {
		*p1++ = *(p+1);
		*p1++ = *p;
		p++;
		p++;
	}
	*p1 = '\0';

	/* Ignore leading spaces */
	while (s[0] == ' ') {
		memmove(s, s + 1, strlen(s));
	}
	l = strlen(s);

	/* Do not print spaces */
	while ((l > 0) && (s[l - 1] == ' '))  {
		s[--l] = '\0';
	}
}

void PrintMoreIdentifyData( char * pIDbuf)
{
	unsigned short *pBuf;
	unsigned long tmp,i, first, stream_trans_time, stream_latency_time;

	pBuf = (unsigned short *)pIDbuf;

	printf ("Decoding of Identify parametrs according to ATA7:\n");

	tmp = ATA_get_ulong( (unsigned char * ) &pBuf[100]);
	printf ("dwTotalSectors = %lu \n",tmp);

    tmp = ATA_get_ulong( (unsigned char * ) &pBuf[215]);
	if (tmp){
		printf ("NV cach size = %lu \n",tmp*512);
	}else{
		printf ("NV cach size = N/A \n");
	}
	tmp = ATA_get_ushort( (unsigned char * ) &pBuf[217]);
	printf ("Rotation speed = %lu \n",tmp);
	tmp = ATA_get_ushort( (unsigned char * ) &pBuf[21]);
	if (tmp){
		printf ("Buffer size = %lu KB\n",tmp/2); /* tmp is in sectors */
	}else{
		printf ("Buffer size = N/A \n");
	}
	tmp = ATA_get_ushort( (unsigned char * ) &pBuf[75]);
	printf ("Queue depth = %lu \n",tmp);

	tmp = ATA_get_ushort((unsigned char * ) &pBuf[80]);
	first = 1;
	/* caculate ATA version from value at word 80 */
	/* for each version a bit is set, thus previous version support can be indicated */
	for( i=0;i<14;i++)	{
		if( tmp & (((unsigned long)1)<<i) ) 	{
			first = 0;
		}
		else if (!first) {
			break;
		}
	}
	printf("ATA supported: %lu\n",i-1);
	tmp = ATA_get_ushort((unsigned char * ) &pBuf[81]);
	ReportMinorRevision(tmp);

	printf("\nCapabilities:\n");
	tmp = ATA_get_ushort((unsigned char * ) &pBuf[82]);
	ReportCapabilitiesWord82(tmp);
	tmp = ATA_get_ushort((unsigned char * ) &pBuf[83]);
	ReportCapabilitiesWord83(tmp);
	tmp = ATA_get_ushort((unsigned char * ) &pBuf[84]);
	ReportCapabilitiesWord84(tmp);
	tmp = ATA_get_ushort((unsigned char * ) &pBuf[106]);
	ReportCapabilitiesWord106(tmp);
	tmp = ATA_get_ushort((unsigned char * ) &pBuf[119]);
	ReportCapabilitiesWord119(tmp);
	tmp = ATA_get_ushort((unsigned char * ) &pBuf[120]);
	ReportCapabilitiesWord120(tmp);

	if (tmp &0x10) {
		printf("\nStream parameters:\n");
		tmp = ATA_get_ushort((unsigned char * ) &pBuf[95]);
		printf ("Stream Minimum Request Size (blocks) = %lu \n",tmp);
		i = ATA_get_ulong((unsigned char * ) &pBuf[98]);
		printf ("CCTL (usec) = %lu \n",i);
		stream_trans_time = i * ATA_get_ushort((unsigned char * ) &pBuf[96])/65536;
		printf ("Streaming Transfer Time - DMA (usec) = %lu \n",stream_trans_time);
		stream_latency_time = i * ATA_get_ushort((unsigned char * ) &pBuf[97])/256;
		printf ("Streaming Access Latency - DMA and PIO (usec) = %lu \n",stream_latency_time);
		tmp = stream_latency_time + 1000*stream_trans_time;
		printf ("Time for 1000 sectors stream DMA (usec) = %lu \n",tmp);
		stream_trans_time = i * ATA_get_ushort((unsigned char * ) &pBuf[104])/65536;
		printf ("Streaming Transfer Time - PIO (usec) = %lu \n",stream_trans_time);
		tmp = stream_latency_time + 1000 * stream_trans_time;
		printf ("Time for 1000 sectors stream PIO (usec) = %lu \n\n",tmp);
	}
	tmp = ATA_get_ushort((unsigned char * ) &pBuf[206]);
	if (tmp & ATA_SCT_SUP) {
		printf("SCT feature set is supported\n");
		if (tmp & ATA_SCT_LONG_ACCESS) {
			printf("SCT long access is supported\n");
			s_ECC_len_SCT = 8;	/* indicate SCT long is supported */
		}
		if (tmp & ATA_SCT_SEG_ACCESS) {
			printf("SCT segment access (fill) is supported\n");
		}
		if (tmp & ATA_SCT_ERR_CONTROL) {
			printf("SCT error recovery control is supported\n");
		}
		if (tmp & ATA_SCT_FEATURE_CONTROL) {
			printf("SCT features control (write cache, temp log interval) is supported\n");
		}
		if (tmp & ATA_SCT_DATA_TABLES) {
			printf("SCT data tables (temp. hist.) is supported\n");
		}
	}
}

void ReportMinorRevision(XULONG val)
{
	printf("ATA revision: (0x%lx) ",val);
	switch (val) {
	case 0xD:
		printf("ATA/ATAPI-4 X3T13 1153D revision 6");
		break;
	case 0xE:
		printf("ATA/ATAPI-4 T13 1153D revision 13");
		break;
	case 0xF:
		printf("ATA/ATAPI-4 X3T13 1153D revision 7");
		break;
	case 0x10:
		printf("ATA/ATAPI-4 T13 1153D revision 18");
		break;
	case 0x11:
		printf("ATA/ATAPI-4 T13 1153D revision 15");
		break;
	case 0x12:
		printf("ATA/ATAPI-4 published, ANSI INCITS 317-1998");
		break;
	case 0x13:
		printf("ATA/ATAPI-5 T13 1321D revision 3");
		break;
	case 0x14:
		printf("ATA/ATAPI-4 T13 1153D revision 14");
		break;
	case 0x15:
		printf("ATA/ATAPI-5 T13 1321D revision 1");
		break;
	case 0x16:
		printf("ATA/ATAPI-5 published, ANSI INCITS 340-2000");
		break;
	case 0x17:
		printf("ATA/ATAPI-4 T13 1153D revision 17");
		break;
	case 0x18:
		printf("ATA/ATAPI-6 T13 1410D revision 0");
		break;
	case 0x19:
		printf("ATA/ATAPI-6 T13 1410D revision 3a");
		break;
	case 0x1A:
		printf("ATA/ATAPI-7 T13 1532D revision 1");
		break;
	case 0x1B:
		printf("ATA/ATAPI-6 T13 1410D revision 2");
		break;
	case 0x1C:
		printf("ATA/ATAPI-6 T13 1410D revision 1");
		break;
	case 0x1D:
		printf("ATA/ATAPI-7 published ANSI INCITS 397-2005.");
		break;
	case 0x1E:
		printf("ATA/ATAPI-7 T13 1532D revision 0");
		break;
	case 0x21:
		printf("ATA/ATAPI-7 T13 1532D revision 4a");
		break;
	case 0x22:
		printf("ATA/ATAPI-6 published, ANSI INCITS 361-2002");
		break;
	default:
		printf("reserved or not given");
		break;
	}
	printf("\n");
}

void ReportCapabilitiesWord82(XULONG val)
{
	if (val & 0x01) {
		printf("SMART feature set is supported\n");
	}
	if (val & 0x02) {
		printf("Security Mode feature set is supported\n");
	}
	if (val & 0x04) {
		printf("Removable Media feature set is supported\n");
	}
	if (val & 0x08) {
		printf("mandatory Power Management feature set is supported\n");
	}
	if (val & 0x10) {
		printf("Word 82 Bit 4 should be off\n");
	}
	if (val & 0x20) {
		printf("Write cache is supported\n");
	}
	if (val & 0x40) {
		printf("Look-ahead is supported\n");
	}
	if (val & 0x80) {
		printf("Release interrupt is supported\n");
	}
	if (val & 0x0100) {
		printf("SERVICE interrupt is supported\n");
	}
	if (val & 0x0200) {
		printf("DEVICE RESET command set is supported\n");
	}
	if (val & 0x0400) {
		printf("Host Protected Area feature set is supported\n");
	}
	if (val & 0x0800) {
		printf("Word 82 Bit 11 is obsolete\n");
	}
	if (val & 0x1000) {
		printf("WRITE BUFFER command is supported\n");
	}
	if (val & 0x2000) {
		printf("READ BUFFER command is supported\n");
	}
	if (val & 0x4000) {
		printf("NOP command is supported\n");
	}
	if (val & 0x8000) {
		printf("Word 82 Bit 15 is obsolete\n");
	}
}

void ReportCapabilitiesWord83(XULONG val)
{
	if (val & 0x01) {
		printf("DOWNLOAD MICROCODE command. is supported\n");
	}
	if (val & 0x02) {
		printf("READ DMA QUEUED and WRITE DMA QUEUED commands are supported\n");
	}
	if (val & 0x04) {
		printf("CFA feature set is supported\n");
	}
	if (val & 0x08) {
		printf("Advanced Power Management feature set is supported\n");
	}
	if (val & 0x10) {
		printf("Removable Media Status feature set is supported\n");
	}
	if (val & 0x20) {
		printf("Power-Up In Standby feature set is supported\n");
	}
	if (val & 0x40) {
		printf("The device requires the SET FEATURES subcommand to spin-up after power-up if the Power-Up In Standby feature set is enabled\n");
	}
	if (val & 0x80) {
		printf("defined in Address Offset Reserved Area Boot, INCITS TR27:2001\n");
	}
	if (val & 0x0100) {
		printf("SET MAX security extension is supported\n");
	}
	if (val & 0x0200) {
		printf("Automatic Acoustic Management feature set is supported\n");
	}
	if (val & 0x0400) {
		printf("48-bit Address feature set set is supported\n");
	}
	if (val & 0x0800) {
		printf("Device Configuration Overlay feature set is supported\n");
	}
	if (val & 0x1000) {
		printf("Mandatory FLUSH CACHE command is supported\n");
	}
	if (val & 0x2000) {
		printf("FLUSH CACHE EXT command is supported\n");
	}
	if (!(val & 0x4000)) {
		printf("Word 83 Bit 14 should be set to one\n");
	}
	if (val & 0x8000) {
		printf("Word 83 Bit 15 should be set to zero\n");
	}
}

void ReportCapabilitiesWord84(XULONG val)
{
	if (val & 0x01) {
		printf("SMART error logging is supported\n");
	}
	if (val & 0x02) {
		printf("SMART self-test is supported\n");
	}
	if (val & 0x04) {
		printf("Media serial number field words (205:176) are supported\n");
	}
	if (val & 0x08) {
		printf("Media Card Pass Through Command feature set is supported\n");
	}
	if (val & 0x10) {
		printf("Streaming feature set is supported\n");
	}
	if (val & 0x20) {
		printf("General Purpose Logging feature set is supported\n");
	}
	if (val & 0x40) {
		printf("WRITE DMA FUA EXT and WRITE MULTIPLE FUA EXT commands are supported\n");
	}
	if (val & 0x80) {
		printf("WRITE DMA QUEUED FUA EXT command is supported\n");
	}
	if (val & 0x0100) {
		printf("64 bit world wide name is supported\n");
	}
	if (val & 0x0200) {
		printf("URG bit for READ STREAM DMA EXT and READ STREAM EXT commands is supported\n");
	}
	if (val & 0x0400) {
		printf("URG bit for WRITE STREAM DMA EXT and WRITE STREAM EXTcommands. is supported\n");
	}
	if (val & 0x0800) {
		printf("Word 84 Bit 11 is reserved for technical report\n");
	}
	if (val & 0x1000) {
		printf("Word 84 Bit 12 is reserved for technical report\n");
	}
	if (val & 0x2000) {
		printf("IDLE IMMEDIATE with UNLOAD FEATURE is supported\n");
	}
	if (!(val & 0x4000)) {
		printf("Word 84 Bit 14 should be set to one\n");
	}
	if (val & 0x8000) {
		printf("Word 84 Bit 15 should be set to zero\n");
	}
}

void ReportCapabilitiesWord106(XULONG val)
{
	int tmp;
	
	tmp = val & 0x7;
	printf("Device have %d logical sectors per physical sector\n", 1 << tmp);
	
	if (val & 0x1000) {
		printf("Physical sector size is larger than 512 bytes\n");
	}
	if (val & 0x2000) {
		printf("Device have multiple logical sectors per physical sector\n");
	}
	if (!(val & 0x4000)) {
		printf("Word 106 Bit 14 should be set to one\n");
	}
	if (val & 0x8000) {
		printf("Word 106 Bit 15 should be set to zero\n");
	}
}

void ReportCapabilitiesWord119(XULONG val)
{
	if (val & 0x02) {
		printf("Write-Read-Verify feature set is supported\n");
	}
	if (val & 0x04) {
		printf("WRITE UNC is supported\n");
	}
	if (val & 0x08) {
		printf("READ and WRITE DMA EXT GPL is supported\n");
	}
	if (val & 0x10) {
		printf("The segmented feature for DOWBLOAD MICROCODE is supported\n");
	}
	if (val & 0x20) {
		printf("Free-fall Control feature set is supported\n");
	}
	if (!(val & 0x4000)) {
		printf("Word 119 Bit 14 should be set to one\n");
	}
	if (val & 0x8000) {
		printf("Word 119 Bit 15 should be set to zero\n");
	}
}

void ReportCapabilitiesWord120(XULONG val)
{
	if (val & 0x02) {
		printf("Write-Read-Verify feature set is enabled\n");
	}
	if (val & 0x04) {
		printf("WRITE UNC is enabled\n");
	}
	if (val & 0x08) {
		printf("READ and WRITE DMA EXT GPL is enabled\n");
	}
	if (val & 0x10) {
		printf("The segmented feature for DOWBLOAD MICROCODE is enabled\n");
	}
	if (val & 0x20) {
		printf("Free-fall Control feature set is enabled\n");
	}
	if (!(val & 0x4000)) {
		printf("Word 119 Bit 14 should be set to one\n");
	}
	if (val & 0x8000) {
		printf("Word 119 Bit 15 should be set to zero\n");
	}
}

/*
	misc functions
*/
static void PrintStreamingErrors(XHDDLOW_ATA_CMD *pATA_Cmd)
{
	unsigned long tmp;
	if (pATA_Cmd->pATARegs->CmdStat & ATA_DWE_BIT) {
/*  not seem to be supported 
		STTBX_Print("Deferred Write Error occured. Read Write Stream Log\n"); */
	}
	if (pATA_Cmd->pATARegs->CmdStat & ATA_SE_BIT) {
		/* stream error, error register is not valid */
		XDBG_Printf("Stream Error (RC ON) Status=0x%x\n", pATA_Cmd->pATARegs->CmdStat);
	}
	else {
		XDBG_Printf("ATA error: Status =0x%x, FeaturesReg = 0x%x", pATA_Cmd->pATARegs->CmdStat,pATA_Cmd->pATARegs->FeaturesErr);
		if (pATA_Cmd->pATARegs->FeaturesErr & ATA_ICRC_BIT) {
			XDBG_Printf(": ICRC");
		}
		if (pATA_Cmd->pATARegs->FeaturesErr & 0x40) {
			XDBG_Printf(": UNC");
		}
		if (pATA_Cmd->pATARegs->FeaturesErr & 0x4) {
			XDBG_Printf(": ABRT");
		}
		if (pATA_Cmd->pATARegs->FeaturesErr & 0x1) {
			XDBG_Printf(": CCTO");
		}
		if (pATA_Cmd->pATARegs->FeaturesErr & 0x10) {
			XDBG_Printf(": IDNF");
		}
		XDBG_Printf("\n");
	}

	tmp = ((unsigned long) pATA_Cmd->pATARegs->Head) & 0xf;
	tmp <<= 8;
	tmp += pATA_Cmd->pATARegs->CylinderHigh;
	tmp <<= 8;
	tmp += pATA_Cmd->pATARegs->CylinderLow;
	tmp <<= 8;
	tmp += pATA_Cmd->pATARegs->Sector;
	XDBG_Printf(" First UNC LBA = %ld,",tmp);

	tmp = 0;
	/* tmp = pAPT->PreviousTaskFile[1];
	tmp <<= 8; */
	tmp += pATA_Cmd->pATARegs->SectorCount;
	XDBG_Printf(" length (sectors) = %ld\n", tmp);
}

static void PrintATAErrorss(XHDDLOW_ATA_CMD *pATA_Cmd)
{
	XDBG_Printf("ATA command completed with error. Status=0x%x \n", pATA_Cmd->pATARegs->CmdStat );
	XDBG_Printf("FeaturesReg = 0x%x",pATA_Cmd->pATARegs->FeaturesErr);
	if (pATA_Cmd->pATARegs->FeaturesErr & ATA_ICRC_BIT) {
		XDBG_Printf(": ICRC");
	}
	if (pATA_Cmd->pATARegs->FeaturesErr & ATA_UNC_BIT) {
		XDBG_Printf(": UNC");
	}
	if (pATA_Cmd->pATARegs->FeaturesErr & ATA_ABRT_BIT) {
		XDBG_Printf(": ABRT");
	}
	if (pATA_Cmd->pATARegs->FeaturesErr & 0x1) {
		XDBG_Printf(": AMNF");
	}
	if (pATA_Cmd->pATARegs->FeaturesErr & ATA_IDNF_BIT)
	{
		XDBG_Printf(": IDNF");
	}
	XDBG_Printf("\n");
	XDBG_Printf("SectorCountReg = 0x%x\n", pATA_Cmd->pATARegs->SectorCount);
	XDBG_Printf("SectorNumberReg = 0x%x\n",pATA_Cmd->pATARegs->Sector);
	XDBG_Printf("CylLowReg = 0x%x\n",pATA_Cmd->pATARegs->CylinderLow);
	XDBG_Printf("CylHighReg = 0x%x\n",pATA_Cmd->pATARegs->CylinderHigh);
	XDBG_Printf("CylHeadDrv = 0x%x\n",pATA_Cmd->pATARegs->Head);
}

void PrtATAErrors(XHDDLOW_ATA_CMD *pATA_Cmd)
{
	char stat;
	
	stat = pATA_Cmd->pATARegs->CmdStat;
		if (stat & ATA_ERR_BIT) {
			/* err bit is set in status */
			if (pATA_Cmd->ata_cmd_mode & F_ATA_FLAGS_STREAM_CMD) {
			  PrintStreamingErrors(pATA_Cmd);
			}
			else {
				PrintATAErrorss(pATA_Cmd);
			}
		}
		else if ((stat & ATA_SE_BIT) && (pATA_Cmd->ata_cmd_mode & F_ATA_FLAGS_STREAM_CMD)) {
			/* stream err bit is set in status */
			PrintStreamingErrors(pATA_Cmd);
		}
		else {
			printf("XHddLowExecATACommand: completed with Status=0x%x \n", stat);
		}
}


static int CheckSetBusyIdentifyReadyFlag(void)
{
	int val;
	OS_CLAIM_FSCRITICAL()
	val = s_identify_valid;
	s_identify_valid = IDENTIFY_STAT_IN_PROGRESS;
	OS_RELEASE_FSCRITICAL()
	return val;
}

static void SetIdentifyReadyFlag(int val)
{
	OS_CLAIM_FSCRITICAL()
	s_identify_valid = val;
	OS_RELEASE_FSCRITICAL()
}

/*===========================================================================*/
/** @brief This function checks if the bad sector was created by the NDS ATA Wrapper. 
@param [in] msd_dev_id device identifier 
@param [in] lba sector address on the disk
@param [out] was_bad_sector_created_by_NAW TRUE if the bad sector at the given address was created by NAW,
FALSE otherwise. 
@return XSTATUS X_ERROR upon error. XSTATUS_OK otherwise. 
*/
XSTATUS NAW_CheckBadSectorOrigin(MSD_DEVICE_ID msd_dev_id, XI64 * lba, int * was_bad_sector_created_by_NAW)
{
	*was_bad_sector_created_by_NAW = 0;
	return XSTATUS_OK;
}
XSTATUS NAW_FixBadSector(MSD_DEVICE_ID msd_dev_id, XI64 * address_of_bad_sector)
{
	return NAW_CreateBadSector(msd_dev_id, address_of_bad_sector);
}

/*===========================================================================*/
/** @brief This function is a wrapper for sending ReadVerify (extended) command to disk drive
@param [in] msd_dev_id device identifier 
@param [in] lba sector address on the disk
@param [in] count number of sectors to verify. Must be smaller or equal 32*1024*1024. 
@param [out] address_of_bad_sector if the read verify operation encountered bad sectors in the specified chunk, 
holds the address of the bad sector. If there was no bad sector, this variable 
holds 0.
@return XSTATUS X_ERROR upon error. XSTATUS_OK otherwise. Note that if a bad sector was found, XSTATUS_OK will
be returned and the address of the bad sector will be in address_of_bad_sector. 
*/
XSTATUS NAW_ReadVerify(MSD_DEVICE_ID msd_dev_id, XI64 * lba, unsigned long count, XI64* address_of_bad_sector, int * was_bad_sector_found)
{
	XHDDLOW_ATA_CMD ATA_Cmd;
	unsigned int dwReturned,size;
	XSTATUS status;
	XHDDLOW_ATA_REGS ATA_regs;
	XHDDLOW_ATA_REGS ATA_regsExt;
	
	ATA_Cmd.pATARegs = &ATA_regs;
	ATA_Cmd.pATARegsExt = &ATA_regsExt;
	
	ATA_Cmd.pATARegs->FeaturesErr = 0;
	ATA_Cmd.pATARegsExt->FeaturesErr = 0;
	ATA_Cmd.pATARegs->Head    = 0xa0;
	ATA_Cmd.ata_cmd_mode = F_ATA_FLAGS_DATA_NONE | F_ATA_FLAGS_48BIT_CMD;
//	ATA_Cmd.ata_cmd_mode = F_ATA_FLAGS_DATA_NONE;
	lba2ATAregs(&ATA_Cmd, lba, count);
	size = 0;
	/* write command code */
	ATA_Cmd.pATARegs->CmdStat = ATA_RV_SECTORS_EXT;
	/* send read verify command to disk drive */
	*was_bad_sector_found = 0;
	status = MSD_HIGH_ExecATACommand(msd_dev_id, &ATA_Cmd, NULL, size, &dwReturned, NULL);
	if ((status == XSTATUS_OK) && (ATA_Cmd.pATARegs->CmdStat & ATA_ERR_BIT) &&  (ATA_Cmd.pATARegs->FeaturesErr & ATA_UNC_BIT)) {
		*was_bad_sector_found = 1;
		ATAregs2lba(&ATA_Cmd, address_of_bad_sector);
		checkBadSectorAddressBug(address_of_bad_sector , lba, count);
	}

	return(status);
}

/* 
    A Linux bug: in the bad sector return address only first 24 bits are set
    			  and the rest are zeros.
    The fix: if the bad sector return address is not between first and last lba
    		  of the scan range - calculate the missing bits form the scan range
    		  params.
    notes:
    1. change of the high bits (>24) can occurs every 8GB, while the maximal scan range is 32MB (16 bit),
    	 so there can be up to one change in the high bits.
    2. as result of 1, we need to consider case : high bits (>24) of start_lba are diff form the out_lba.
		    
*/
static void checkBadSectorAddressBug(XI64* bad_sector_lba,  XI64 * start_lba, unsigned long count)
{
	XI64	result, out_lba;

	XI64SetLong(&out_lba, 0, count+1); 
	XI64Add(&out_lba, &out_lba, start_lba);
	
	/* the bad sector lba is out of scan range */
	if (!((XI64GE(bad_sector_lba,start_lba))&&(!XI64GE(bad_sector_lba, &out_lba))))
	{
		/* take the 25th-64th bits form the start lba of the range */
		fixBadSectorAddressBug(bad_sector_lba , start_lba, &result );
				
		/* 
		   if the result is smaller  - start_lba and end_lba has diff high bits (>24)
		   and the bad sector lba should have the high bits of the last lba 
		*/
		if (!XI64GE(&result ,start_lba))
		{
			/*  take the 25th-64th bits form the last lba in the region */
			fixBadSectorAddressBug(bad_sector_lba , &out_lba, &result );
		}
		XI64Set(bad_sector_lba, &result);	
	}
}

/* 
	set in result the first 24 bits of lba_to_fix and the 25th-64th bits of correct_lba.
	note: the high bits (>24) of lba_to_fix are zeros.
*/
static void fixBadSectorAddressBug(XI64* lba_to_fix,  XI64 * correct_lba, XI64 * result)
{
	unsigned long low, to_fix_low;
	long high, to_fix_high;

	XI64GetLong(lba_to_fix, &to_fix_high, &to_fix_low);
	XI64GetLong(correct_lba, &high, &low);
	/* ignore the first 24 bit of the correct_lba */
	low >>= 24;
	low <<= 24;
	/* 
	    set the rest of correct_lba in the lba_to_fix: 
	    the 25th-32th bit of low and the high value 
	 */
	to_fix_low += low; 
	XI64SetLong(result, high, to_fix_low);		
}


/*===========================================================================*/
/* bad sector creation functions  OLD TO BE REFACTOR                 */
/*===========================================================================*/
#if 0
/*===========================================================================*/
/* This function allows the caller to create bad sectors in a specific file.

	[in] driveno drive number for which callback is sent  
	[in] name name of file  
	[in] start_offset The relative address (in the file)  of the first sector to make bad
	[in] count Number of bad sectors to make
	[in] interval Sector offset between bad sectors, If 1 then all will be make bad.
	
	return XSTATUS Completion ststus. Possiable error values:
	- XSTATUS_NOT_AVAILABLE ecc error creation is not enabled
*/
XSTATUS XHddTools_ECC_CreateInFile(int driveno, char *name, int start_offset, unsigned long count, int interval)
{
	XSTATUS res;
	XDBG_Printf("XHddTools_ECC_CreateInFile driveno=%d\n",driveno);	
//	res = ECCErrSetOffset(start_offset);
	if (res != XSTATUS_OK)
		return res;
//	res = ECCErrSetInterval(interval);
	if (res != XSTATUS_OK)
		return res;
//	ECCErrSetCount(count);
	return InsertBadsectorsToRecording(name);
}

/*===========================================================================*/
/* This function allows the caller to create bad sectors in a specific XTVFS region

	[in] driveno drive number for which callback is sent  
	[in] region name of region . Valid region names are: DFAT1; DFAT2; VFAT1; VFAT2; ROOTDIR 
	[in] start_offset The relative address (in the region)  of the first sector to make bad
	[in] count Number of bad sectors to make
	[in] interval Sector offset between bad sectors, If 1 then all will be make bad.
	
	return XSTATUS Completion ststus. Possiable error values:
	- XSTATUS_NOT_AVAILABLE ecc error creation is not enabled
*/
XSTATUS  XHddTools_ECC_CreateInRegion(int driveno, XTVFS_DISK_REGION_TYPE region, int start_offset, unsigned long count, int interval)
{
	XDEBUG_DEFINE_FUNC(XHddTools_ECC_CreateInRegion) /* automatically added */ 
	unsigned long RegionStartAddress;
	unsigned long Regionsize;
	
	GetRegionRange(region,  &RegionStartAddress, &Regionsize );
	if (RegionStartAddress == ((unsigned long) -1) || Regionsize == ((unsigned long) -1)) {
		XDEBUG_ERROR_0(0u,"XHddTools_ECC_CreateInRegion: Region data is not avaiable !!!!!");
		return XSTATUS_NOT_AVAILABLE;	/* Region data not avaiable */
	}
	if ((count * ((unsigned long)interval)) > Regionsize) {
		XDEBUG_ERROR_0(0u,"XHddTools_ECC_CreateInRegion: Count * interval > region size !!!! ");
		return XSTATUS_PARAM_ERROR;
	}
//	XHddTools_ECC_CreateMany(driveno, RegionStartAddress+start_offset, count, interval);	
	return XSTATUS_OK;
}


/*===========================================================================*/
/* Scan given dir. For each stream file, insert bad sectors according to offset and interval.
	in] dirName Directory name   (=recording name) to insert ecc errors
	return XSTATUS Completion ststus. Possiable error values:
*/
XSTATUS InsertBadsectorsToRecording(char *dirName)
{
	int context;

	XDBG_Printf("Make ECC errors in recording %s\n",dirName);
	context = GetUserContext();
	
	XTVFS_EnumerateEx("\\",  XTVFS_MATCH_FILES ,dirName, 0, context, XtvSpoilEnumcb);

	return XTVFS_SUCCEED;
}



void SetECCLength(char * pModelStr)
{
	s_ecc_len = 8;
}

/*===========================================================================*/
/* Callback function. Called by XTVFS_EnumerateEx when file is mached. 
     Create ecc errors in the file according to 
	[in] path Pointer to file name+path string
	[in] pstat Pointer to xtvfsStatusObject structure assiciated with the file
	return XSTATUS Completion ststus. Possiable error values:
*/
int XtvSpoilEnumcb(char *path,xtvfsStatusObject *pstat)
{
	XDEBUG_DEFINE_FUNC(XtvSpoilEnumcb) /* automatically added */ 
	long			high;
	unsigned long	file_size;
	FINODE *pi;
	DROBJ *p;
	LPARTITION *plpart;
	CLUSTERTYPE cl;
	unsigned long chunk_len ;
	unsigned long cluster, previous_cluster, chunk_start_sector, chunk_end_sector;
	unsigned long count, current_size, total_count;
	unsigned long chunk_offset, next_sector_for_ecc_creation;
	XSTATUS res;
	long highLba = 0;
	XI64 xtmp;

	/* get LSB and MSB of file size */
	XI64GetLong(&pstat->fsize, &high, &file_size);

	/* find the first cluster of the file */
	p = pstat->private_pobj;
	plpart = p->plpart;
	pi = p->finode;
	current_size = 0;
	total_count = 0;
	
	XDBG_Printf(" Analyzing File %s, size is %u, path is %s\n", pstat->lfname, file_size, path);
	cl= pc_finode_cluster(plpart, pi);
	if (cl < 2) {
		/* error -> abort this entry */
		XDEBUG_ERROR_3(0u,"XtvSpoilEnumcb: File %s, size is %lu, starting cluster is %lu !!!!!",
				pstat->lfname, file_size,cl);
		return XSTATUS_PARAM_ERROR;	
	}
	chunk_len = 1;	/* file size is at least one cluster */
	chunk_offset = s_ecc_start_offset;
	/* convert file size to sectors */
	high = 0;
	if (file_size%512) {
		high = 1;
	}
	file_size = file_size/512 + high;
	cluster = cl;
	previous_cluster = cluster;
	while( cluster != 0 ){
		current_size += plpart->secpalloc;
		/* find contiguous clusters */
		cluster = pc_clnext(plpart, cluster);
		if (cluster == previous_cluster+chunk_len) {
			chunk_len++;
		}
		else {
			/* not contiguous any more */
			chunk_start_sector = pc_cl2lba(plpart,previous_cluster);
			if (chunk_start_sector == 0) {
				XDEBUG_ERROR_0(0u,"XtvSpoilEnumcb: problem in pc_cl2lba!!!!!");
				return X_ERROR;	
			}
			chunk_end_sector = chunk_start_sector + ((unsigned long) plpart->secpalloc) * chunk_len - 1;
			/* print chunk information */
			XDBG_Printf("      chunk at cluster=%u, len=%u, sector = %u:%u\n",
					previous_cluster,chunk_len, chunk_start_sector, chunk_end_sector);
			/* make ecc error on this area */
			if (current_size > file_size) {
				/* last chunk */
				chunk_end_sector -= current_size - file_size;
			}
			next_sector_for_ecc_creation = chunk_start_sector + chunk_offset;
			if ( next_sector_for_ecc_creation <= chunk_end_sector) {
				/* next ECC error address in current chunk */
				/* find how many  in chunk */
				count = (chunk_end_sector - next_sector_for_ecc_creation + 1) / s_ecc_interval;
				if ((chunk_end_sector - next_sector_for_ecc_creation + 1) % s_ecc_interval) {
					count++;
				}
				if (total_count + count > s_ecc_count) {
					count = s_ecc_count - total_count;
				}
				XI64SetLong(&xtmp, highLba, next_sector_for_ecc_creation);
				res =  NAW_CreateBadSector(plpart->phpart->pdrive->disk_number, &xtmp);
//				res = ECCErrCreate(plpart->phpart->pdrive->disk_number, next_sector_for_ecc_creation, count);
				if (res) {
					return res;
				}
				total_count += count;
				if (total_count>=s_ecc_count) {
					break;
				}
				next_sector_for_ecc_creation += s_ecc_interval*(count-1);
				/* next chunk offset */
				chunk_offset = s_ecc_interval - (chunk_end_sector - next_sector_for_ecc_creation + 1);
			}
			else {
				/* next location is behinde current chunk */
				chunk_offset = chunk_offset -(chunk_end_sector-chunk_start_sector+1);
			}
			/* prepare for next chunk */
			chunk_len = 1;
			previous_cluster = cluster;
		}
	}
	return XTVFS_SUCCEED;
}


void fill_sector(unsigned long lba, char fill_data_pattern)
{
	char str[512];

	memset(str,fill_data_pattern,512);
	/* write sector */
//	RdWrExec(0,str, lba, 1, F_ATA_FLAGS_DATA_OUT_CMD | F_ATA_FLAGS_48BIT_CMD, ATA_WR_SECTORS_EXT);
}
#endif
