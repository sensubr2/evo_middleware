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
#include "msd_high.h"
#include "xtvfs_xdebug.h"
#include "xtvfs_ATA_Wrapper_low.h"
#include "SMARTSupport.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("nds_ATA_Wrapper_low.c",XFS)


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void lba2ATAregs(XHDDLOW_ATA_CMD *pATA, XI64 *lba, unsigned long bc);
static void ATAregs2lba(XHDDLOW_ATA_CMD *pATA, XI64 *lba);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/

XSTATUS ATA_PIO_RdWr(MSD_DEVICE_ID msd_dev_id, char *data, XI64 *lba, unsigned long bc, unsigned int flags, unsigned char opcode)
{
	XHDDLOW_ATA_CMD ATA_Cmd;
	unsigned int dwReturned,size;
	XSTATUS status;
	XHDDLOW_ATA_REGS ATA_regs;
	XHDDLOW_ATA_REGS ATA_regsExt;

	XDEBUG_DEFINE_FUNC(ATA_PIO_RdWr);
	
	ATA_Cmd.pATARegs = &ATA_regs;
	ATA_Cmd.pATARegsExt = &ATA_regsExt;
	
	ATA_Cmd.pATARegs->FeaturesErr     = 0x00;
	if (opcode == ATA_WRITE_UNC_EXT) {
		ATA_Cmd.pATARegs->FeaturesErr = 0x55;	/* select 'pseudo uncorrectable' error type. See ATA-8 for details */
	}
	ATA_Cmd.pATARegsExt->FeaturesErr = 0x00;
	ATA_Cmd.pATARegs->Head    = 0xa0;
	ATA_Cmd.ata_cmd_mode = flags;
	lba2ATAregs(&ATA_Cmd, lba, bc);
	size =0;
	if (flags & (F_ATA_FLAGS_DATA_IN_CMD | F_ATA_FLAGS_DATA_OUT_CMD)) {
		size = (unsigned int)bc*512;
	}
	/* write command code */
	ATA_Cmd.pATARegs->CmdStat = opcode;
	XDEBUG_LOW_REPORT_4(0u, "Enter: dev=%d, lba=%s, bc=%lu, bufsize=%u", 
						(int)msd_dev_id, XI64ToChar(lba), bc, size);
	status = MSD_HIGH_ExecATACommand(msd_dev_id, &ATA_Cmd, data, size, &dwReturned, NULL);
	ATAregs2lba(&ATA_Cmd, lba);
/* no need to report errors  */
/* if need then use :
	if (status != XSTATUS_OK) {
		status = ATA_checkErrors(&ATA_Cmd);
	}
*/
	return(status);
}

/* wrapper simplfy the usage of Identify Device command */
XSTATUS ATA_Identify_Device(MSD_DEVICE_ID msd_dev_id, char *buff)
{
	XI64 xlba;
	int blockCount = 1;

	XI64SetLong(&xlba, 0, 0);
	return ATA_PIO_RdWr(msd_dev_id, buff, &xlba, blockCount, F_ATA_FLAGS_DATA_IN_CMD, ATA_IDENTIFY);
}

/*--------------------------------------------------------------------------------------*/
XSTATUS ATA_GetDiskSectorInfo(MSD_DEVICE_ID msd_dev_id, SECTOR_SIZE_INFO *pinfo)
{
	XDEBUG_DEFINE_FUNC(ATA_Get4kDriveInfo)
	XSTATUS status = X_ERROR;
	byte buff[512];
	word tmp;
	int logSecPerPhySecLog;

	status = ATA_Identify_Device(msd_dev_id, (char *)buff);
	XERR_GO_S(XSTATUS_OK == status);

	/* default values in case drive do not support this type of information */
	pinfo->bytesPerLogicalSector = 512;
	pinfo->bytesPerPhysicalSector = 512;
	pinfo->sectorAligment = 0;

	/* Analyze the sector size information within teh Identify data.
		See ATA specification for details */
	tmp = to_WORD(&buff[ATA_IDENT_LOG_PHYS_OFFSET*2]);
	if ((tmp & 0xe000) == 0x6000) {
		/* valid logical sectors per physical sector information */
		logSecPerPhySecLog = tmp & 0xf; 
		/* sector size =  2 ^ logSecPerPhySecLog */
		pinfo->bytesPerPhysicalSector = (1ul)<<logSecPerPhySecLog;

		if (tmp &0x1000) {
			/* Logical sector size is specified.  */
			pinfo->bytesPerLogicalSector = to_WORD(&buff[ATA_IDENT_BLK_SIZE_LOW_OFFSET*2]);
			tmp = to_WORD(&buff[ATA_IDENT_BLK_SIZE_HIGH_OFFSET*2]);
			pinfo->bytesPerLogicalSector +=  ((unsigned long)tmp) <<16;
		}
		pinfo->bytesPerPhysicalSector *= pinfo->bytesPerLogicalSector;

		tmp = to_WORD(&buff[ATA_IDENT_SECTOR_ALIGN_OFFSET*2]);
		if ((tmp & 0xc000) == 0x4000) {
			/* sector alignment value valid */
			pinfo->sectorAligment = tmp & 0x3fff;
		}
	}

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
		return status;
	
}

/*--------------------------------------------------------------------------------------*/
/* wrapper simplfy the udage of SMART commands */
XSTATUS ATA_EXEC_SMART(MSD_DEVICE_ID msd_dev_id, char *pBuf, F_ATA_CMD_MODE flags, unsigned char opcode, int bc, int page)
{
	XDEBUG_DEFINE_FUNC(ATA_EXEC_SMART)
	XHDDLOW_ATA_CMD ATA_Cmd;
	unsigned int dwReturned,size;
	XSTATUS status;
	XHDDLOW_ATA_REGS ATA_regs;

	XDEBUG_LOW_REPORT_6(0u,"Enter: deviceId = %d, pBuf = 0x%p, opcode=%x, page=%x, bc=%x, flags=%x",
						(int)msd_dev_id, pBuf,opcode, page, bc, (int)flags);
	ATA_Cmd.pATARegs = &ATA_regs;
	ATA_Cmd.pATARegsExt = NULL;

	ATA_Cmd.pATARegs->FeaturesErr     = opcode;
	ATA_Cmd.pATARegs->SectorCount  = bc;  
	ATA_Cmd.pATARegs->Sector =  page;
	ATA_Cmd.pATARegs->CylinderLow =   SMART_LCYL; 
	ATA_Cmd.pATARegs->CylinderHigh =    SMART_HCYL;
	ATA_Cmd.pATARegs->Head    = 0xa0;   /* bit 6 = LBA mode */

	/* SMART code  */
	ATA_Cmd.pATARegs->CmdStat = ATA_SMART;
	ATA_Cmd.ata_cmd_mode = flags;
	size = bc * 512;
	status = MSD_HIGH_ExecATACommand(msd_dev_id, &ATA_Cmd, pBuf, size, &dwReturned, NULL);
	if (status == XSTATUS_OK) {
		if (page==0xe0  && opcode == 0xd6 && ATA_Cmd.pATARegs->FeaturesErr == 0) {
			XDEBUG_LOW_REPORT_1(0u, "ECC length is %d\n",ATA_Cmd.pATARegs->SectorCount);
		}
	}
	else {
//		status = check_ATA_errors(&ATA_Cmd);
	}
	return(status);
}

/*--------------------------------------------------------------------------------------*/
/*
	Supprt functions
*/

/* spilt lba address to ATA registers */
static void lba2ATAregs(XHDDLOW_ATA_CMD *pATA, XI64 *lba, unsigned long bc)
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
		/* update block count as well. In extended mode it is 16 bits */
		pATA->pATARegsExt->SectorCount  = (unsigned char)((bc>>8) & 0xff);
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
static void ATAregs2lba(XHDDLOW_ATA_CMD *pATA, XI64 *lba)
{
	unsigned long low;
	long high;
	
	if (pATA->ata_cmd_mode & F_ATA_FLAGS_48BIT_CMD) {
		low = 0;
		high = pATA->pATARegsExt->CylinderHigh;
		high <<= 8;
		high += pATA->pATARegsExt->CylinderLow;
		high <<= 8;
		high += pATA->pATARegsExt->Sector;
	}
	else {
		high = 0;
		low = (unsigned long)pATA->pATARegs->Head & 0xf;
		low <<= 8;
	}
	low += (unsigned long)pATA->pATARegs->CylinderHigh;
	low <<= 8;
	low += (unsigned long)pATA->pATARegs->CylinderLow;
	low <<= 8;
	low += (unsigned long)pATA->pATARegs->Sector;

	XI64SetLong(lba, high, low);
	
}

/* retrieve S.M.A.R.T attributes  */
XSTATUS ATA_GetSMARTAttributes(char *pBuf)
{
    XSTATUS status = XSTATUS_ERROR;

#ifdef XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH
    status = GetSMARTAttributes(pBuf);
#endif

    return(status);
}
