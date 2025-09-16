/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014-
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  \Implementation details:

    Project:		XTV
	Module:			XTVFS
	File:			xtvhdlinux.c
	Author:			Semion Zak
	Date:			29/05/2000

	Description:	Low level HD interface Linux User space implementation
\*****************************************************************************/

#define _FILE_OFFSET_BITS 64	/* type off_t will become 64 bit for sure */
#define _LARGEFILE64_SOURCE     /* This must be defined in order to use the 'lseek64' function. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE				/* For supporting writing to large files (>2GB) in Linux */
#endif
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef XTVSER_WINDOWS_ENVIRONMENT
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <linux/fs.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <linux/types.h>
#include <linux/hdreg.h>
#include <scsi/sg.h>
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif
#ifdef mips /* Defined mips=1 by gcc compiler for MIPS */
#include <asm/cachectl.h> /* To manipulate processor cache memory */
#include <sys/cachectl.h>
#endif
#include <fcntl.h>
#else /* this else if for #ifndef XTVSER_WINDOWS_ENVIRONMENT */
#include "WindowsPosixImplementation.h"
#include "linux_hdreg.h"
#include "linux_sg.h"
#endif
/* project include files */
#include "xtvtypes.h"
#include "xtvhd.h"
#include "xtvporting.h"
#include "xtvfsconf.h"
#include "xtvhd_linux.h"
#include "xtvfs.h"
#include "msd_internal.h"
#include "xtvfs_xdebug.h"
#include "xtvfs_driver.h"
#include "xtvfs_ATA_Wrapper_low.h" /* for ATA_PIO_RdWr call */
#include "xtvdisk.h"
#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
#include "xtvfs_internal_test_support.h"
#else
/* can be Evolution live */
#ifdef FUSION
#define FUSION_MODULE
#endif
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvhdlinux.c", XFS)
#define MAX_DEVICE_NAME_LEN 16
#define	XTVHD_LINUX_INVALID_FILE_HANDLE (-1)

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#ifndef S_IRWXG
#define S_IRWXG 00070
#endif
#ifndef S_IRWXO
#define S_IRWXO 00007
#endif
#ifndef S_IRWXU
#define S_IRWXU 00700
#endif
#endif
/* SCSI commands definitions */
/*
 SCSI protocol provides a special command that allow to send ATA command to an ATA drive that is connected via SCSI controller
 Note: any USB mass-storage device is also a SCSI controller, since the USB mass-storage class uses SCSI protocol
 Many USB drives support ATA pass-through by the supporting SAT
 Also Linux versions from 2.6.18 consider SATA as SCSI drives and provides SCSI emultion above the SATA drive.
    Linux also uses the SAT command to  send ATA pass-through commands to teh drive
*/
#define IS_SAT(opcode) ((opcode == SATL_OPCODE_12) || (opcode == SATL_OPCODE_16))
/* JMICRON is a type of USB2ATA controller (chip)  that exist in many stand alone adapters and products */
/* JMICRON uses a vendor uniae SCSI command for ATA pass-through */
#define JMICRON (0xdf)	/* ATA pass-through command opcode */
#define IS_JM(opcode)(opcode == JMICRON)
#define INQUIRY 0x12		/* SCSI opcode for INQUIRY command */
#define VENDOR_OFFSET 8
#define VENDOR_OFFSET_END (VENDOR_OFFSET+8)
#define PRODUCT_OFFSET 16
#define PRODUCT_OFFSET_END (PRODUCT_OFFSET+16)

/* MODE_SENSE and MODE_SELECT are the SCSI command used for raeding and writing configuration parameters */
#define MODE_SELECT 0x15	/* SCSI opcode for MODE_SELECT command */
#define MODE_SENSE 0x1a		/* SCSI opcode for MODE_SENSE command */
#define SELECT_OR_SENSE(opcode) ((opcode == MODE_SELECT) || (opcode == MODE_SENSE))
#define DBD_BIT (0x08)
#define MODE_PAGE_CODE_MASK(page_code_byte) (0x1f & page_code_byte)
#define POWER_CONDITION_MODE_PAGE_CODE (0x1a)
#define MAX_POWER_CONDITION_MODE_PAGE_SIZE (100)

/* Start_stop the SCSI command used for spin down and up */
#define START_STOP_CMD          0x1b
#define START_STOP_CMDLEN       6


enum IO_Operation{
	IO_Read = 0,
	IO_Write = 1
};

#define O_DIRECT_THRESHOLD				9 /* Sectors */ /* Less than this T/H - O_DIRECT is not used */
#define FLUSH_DEBUG_PRINT_THRESHOLD		101
#define IS_DEVICE(devName) (devName[8] == 0)

typedef struct _XTVHD_LINUX_DEVICE {
	MSD_DEVICE_ID	deviceId;							/* The device id*/
	char			DeviceName[MAX_DEVICE_NAME_LEN];	/* System device identifier*/
	int				File;								/* File handle for regular access*/
	int				DirectFile;							/* File handle for direct access */
	int				SectorSize;							/* Sector Size of the device in bytes*/
}XTVHD_LINUX_DEVICE;

typedef struct POWER_CONDITION_MODE_PAGE_ {
	/* Mode parameter header */
	char mode_data_length;
	char medium_type;
	char device_specific_parameter;
	char block_descriptor_length;
	/* power condition mode page */
	char ps_spf_page_code;
	char page_length;
	char reserved;
	char idle_standby;
	long idle_timer;
	long standby_timer;
}POWER_CONDITION_MODE_PAGE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char SERIALNO[] = "Serial Number 007";  /*Same value for all as it seems to be not used*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XTVHD_LINUX_DEVICE XtvhdLinuxDevices[MAX_NUM_DISKS]; /* The devices in the system.*/

#define S_BUFF_SIZE 512
static char s_buff[S_BUFF_SIZE];
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static XSTATUS XtvhdLinux_FindDevice(MSD_DEVICE_ID deviceId, XTVHD_LINUX_DEVICE ** pDevice);
static XSTATUS XtvhdLinux_GetDevice(MSD_DEVICE_ID deviceId, XTVHD_LINUX_DEVICE ** pDevice);
static XSTATUS XtvhdLinux_LowIO(int deviceId, XSECTOR lba, void *buffer, XUSHORT count, enum IO_Operation operation);
static ssize_t LowIO(XTVHD_LINUX_DEVICE *pDevice, int file, enum IO_Operation operation, void *buffer, off_t offset, ssize_t  size_asked);
static XSTATUS XtvhdLinux_ExecATA_ioctl_DRIVE(MSD_DEVICE_ID deviceId, XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,	unsigned int BufSize);
static XSTATUS XtvhdLinux_ExecATA_ioctl_TASKFILE(MSD_DEVICE_ID deviceId, 	XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,	unsigned int BufSize, 	unsigned int *presultSize);
static XSTATUS XtvhdLinux_SCSI_Command(MSD_DEVICE_ID deviceId, unsigned char *cdb,
	unsigned char *sb, int flags,  __u64 lba64, char *pBuf,	unsigned int BufSize, 	unsigned int *presultSize);
static void XtvhdLinux_ATA_Exec_Flags2Lnx(XHDDLOW_ATA_CMD *pATACmd, ide_task_request_t *reqtask, unsigned long xferSize);
static void XtvhdLinux_ATAregs2Exec(XHDDLOW_ATA_CMD *pATACmd, ide_task_request_t *reqtask);
static void XtvhdLinux_ATAregs2Lnx(XHDDLOW_ATA_CMD *pATACmd, ide_task_request_t *reqtask);
static XSTATUS XtvhdLinux_ExecATA_ioctl_SGIO_SAT(MSD_DEVICE_ID deviceId, 	XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,	unsigned int BufSize, 	unsigned int *presultSize);
static void XtvhdLinux_ATAregs2SCSI_SAT(XHDDLOW_ATA_CMD *pATACmd, unsigned char *cdb);
static void XtvhdLinux_sb2ATAregs(XHDDLOW_ATA_CMD *pATACmd, unsigned char *sb);
static void printHEX(unsigned char * ptr, int count, char * title);
static void XtvhdLinux_ATAregs2lba64(XHDDLOW_ATA_CMD *pATACmd, __u64 *lba64);
static int XtvhdLinux_is48BitCommand(XHDDLOW_ATA_CMD *pATACmd);
static int XtvhdLinux_isSCTCommand(XHDDLOW_ATA_CMD *pATACmd);
static XSTATUS XtvhdLinux_CheckDisableStandbyTimeout(MSD_DEVICE_ID deviceId);
static XSTATUS XtvhdLinux_SCSI_INQUIRY(MSD_DEVICE_ID deviceId);

#ifndef FUSION_MODULE
static XSTATUS XtvhdLinux_SCSI_START_STOP(MSD_DEVICE_ID deviceId, int start);
static XSTATUS XtvhdLinux_spindown_HDD(MSD_DEVICE_ID deviceId, XUCHAR opcode);
static XSTATUS XtvhdLinux_wakeup_HDD(MSD_DEVICE_ID deviceId);
#endif

#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
/* JM and ATACB are currently for test support only (e.g cunit, xtvfs_utils) */
static XSTATUS XtvhdLinux_ExecATA_ioctl_SGIO_JM(MSD_DEVICE_ID deviceId, 	XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,	unsigned int BufSize, 	unsigned int *presultSize);
static void XtvhdLinux_ATAregs2SCSI_JM(XHDDLOW_ATA_CMD *pATACmd, unsigned char *cdb);
static void XtvhdLinux_JM2ATAregs(XHDDLOW_ATA_CMD *pATACmd, unsigned char *buf);
static XSTATUS XtvhdLinux_ExecATA_ioctl_SGIO_ATACB(MSD_DEVICE_ID deviceId, 	XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,	unsigned int BufSize, 	unsigned int *presultSize);

static int XtvhdLinux_isCreateBadSectorCommand(XHDDLOW_ATA_CMD *pATACmd, char *pBuf);
static unsigned short XtvhdLinux_get_ushort(unsigned char *address);
static int get_spt_from_disk(int deviceId);
#endif

/*---------------------------------------------------------------------------*/
XSTATUS XHddLowInit(XHddLow_CRITICAL_ERROR_HANDLER errorHandler)
/*!<
  \Description: LowLevel HD layer initialization
  \Parameters:
      \- errorHandler :in :CRITICAL ERROR HANDLER function is provided by File system to report disk problems
  \Returns: XSTATUS_OK on success, X_ERROR on error
\*---------------------------------------------------------------------------*/
{
    int  idx;
	XDEBUG_DEFINE_FUNC(XHddLowInit);

	XDEBUG_LOW_REPORT_1(0u,"Enter: errorHandler=%p", errorHandler);
	/* this statement is only in order to avoid warning.
		the usual way is to use ARGSUSED_PVOID, however adding the header file xtvdisk.h to this file
		cauese a lot of error.*/
	if (NULL == errorHandler) {
		XtvhdLinuxDevices[0].deviceId = INVALID_DEVICE_ID ;
	}
	/*End of warning removal section*/
	for( idx = 0; idx < MAX_NUM_DISKS; idx++) {
		XtvhdLinuxDevices[idx].deviceId = INVALID_DEVICE_ID ;
	}
	XDEBUG_LOW_REPORT_0(0u,"Exit:");
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS XHddLowOpen(int deviceId, XHddLow_DRIVE_INFO* pinfo)
/*!<
    \Description: Open low level drive
    \Parameters:
      \- deviceId   : in  : MSD DeviceId
        \- pinfo        : out : disk info
    \Returns: XSTATUS_OK on success, X_ERROR on error
\*---------------------------------------------------------------------------*/
{
    XSTATUS       status = XTVFS_ERROR;
    int           res;
    XSECTOR       size;
    unsigned long info_size;
    XTVHD_LINUX_DEVICE * pDevice = NULL;
    int retry_cnt = 0;
    int max_retry_cnt = 5;

    XDEBUG_DEFINE_FUNC(XHddLowOpen);

    XDEBUG_LOW_REPORT_1(0u,"Enter: deviceId=%d",deviceId);

    status = XtvhdLinux_GetDevice(deviceId, &pDevice) ;
    XERR_GO_P(status,XSTATUS_OK);

    if(INVALID_DEVICE_ID == pDevice->File) { /* was not opened before, open it now */

        /* Retrying open system call if it fails due to a timing issue */
        do {
            if ((pDevice->DirectFile = open(pDevice->DeviceName, O_RDWR|O_CREAT|O_DIRECT, S_IRWXU|S_IRWXG|S_IRWXO)) == XTVHD_LINUX_INVALID_FILE_HANDLE) {
                ++retry_cnt;
                /* 100ms delay */
                X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() / 10);
            } else {
                break;
            }
        } while (retry_cnt < max_retry_cnt);

        XERR_CHECK_RAISE(XTVHD_LINUX_INVALID_FILE_HANDLE != pDevice->DirectFile, status, X_ERROR);

        if (retry_cnt >= max_retry_cnt) {
            return XTVFS_ERROR;
        }

        pDevice->File = open(pDevice->DeviceName, O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
        XERR_CHECK_RAISE(XTVHD_LINUX_INVALID_FILE_HANDLE != pDevice->File,status, X_ERROR);
    }
    /* Get size of the special device file */
    #ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
        res = ioctl(pDevice->File, BLKGETSIZE64, &size);    /* device size (bytes) */
        size = size>>9;
    #else
        res = ioctl(pDevice->File, BLKGETSIZE, &size);      /* device size lba 32 bits */
    #endif

	XERR_CHECK_RAISE((-1) != res, status, X_ERROR);

	/* Get sector size of the special device file */
	res = ioctl(pDevice->File , BLKSSZGET, &pDevice->SectorSize);
	XERR_CHECK_RAISE((-1) != res, status, X_ERROR);
	/* check if device name contains partition number to avoid error messages about wrong ioctl */
	if (IS_DEVICE(pDevice->DeviceName)) {
		XDEBUG_WARNING_0(0u,"send inquiry");
		XtvhdLinux_SCSI_INQUIRY(deviceId);  /* print manufc. & model, will work with USB stick as well */
	}
	else {
		XDEBUG_WARNING_0(0u,"device is partition");
	}
	XDEBUG_LOW_REPORT_3(0u,"deviceId=%d, disk size=" XSECTOR_FORMAT_STRING" sectors, Linux sector size=%d",deviceId,size, pDevice->SectorSize);
	XERR_CHECK_RAISE(512 == pDevice->SectorSize, status, X_ERROR);

	pinfo->SecPTrack		= 64;
	pinfo->TotalLba			= size;
	pinfo->NumHeads			= 16;

#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
	/* for testing purpose, send identify command and check sector per track value
		This allows to set partition start at 63 or 64
		Alternatively get an emulated value set by tests */
	if (XITS_get_boot_sector_address(pDevice->DeviceName)) {
		pinfo->SecPTrack = XITS_get_boot_sector_address(pDevice->DeviceName);
	}
	else {
		pinfo->SecPTrack = get_spt_from_disk(deviceId);
	}
	if (XITS_Get_emulated_Total_LBA(pDevice->DeviceName)) {
		pinfo->TotalLba = XITS_Get_emulated_Total_LBA(pDevice->DeviceName);
		XDEBUG_LOW_REPORT_2(0u,"DISK SIZE change for test purpose: deviceId=%d, total lba=" XSECTOR_FORMAT_STRING" ",deviceId,pinfo->TotalLba);
	}
#endif
	pinfo->NumCylinders		= (unsigned short)(pinfo->TotalLba/pinfo->SecPTrack/16);
	pinfo->SectorSize		= pDevice->SectorSize;
	pinfo->MediaDescriptor	= 0xf8;
	pinfo->AllocationUnit	= 1;
	/* check that caller allocated sufficient size for pinfo, to include MemBufAlignment
	(old versions did not included it) */
	/* The following is a bit complicated, but it will be correct in case of additional future members to
	XHddLow_DRIVE_INFO structure */
	info_size = (XULONG)&pinfo->MemBufAlignment + sizeof(pinfo->MemBufAlignment) - (XULONG)pinfo;
	if( info_size <= pinfo->StructureSize ){
		pinfo->MemBufAlignment	= pDevice->SectorSize;
	} else {
		XDEBUG_WARNING_3(0u,"deviceId=%d, StructureSize=%u need %u bytes, MemBufAlignment was not set",deviceId,pinfo->StructureSize,sizeof(XHddLow_DRIVE_INFO));
	}

	/*
	    Reserved[0] is the physical sector size used during format only in case
	    of HDI platform in which ATA passthrough is not supported.
	    ATA passthrough is supported in Linux so the field Reserved is not set to
	    the physical sector size
	  */
	memset(pinfo->Reserved, 0, sizeof(pinfo->Reserved));
#ifndef _MSC_VER
	/*  MSCQ1091905:XTVFS Mount fails for USB sticks
	      Seagate USB drives and some WD drives will switch to standby power mode after 5 minutes of no activity by default.
	      Need to disable this feature. Otherwise in some cases, start of playback can take up to 30 seconds, since the drive needs to spin-up
	      Check if the device is supporting  power_condition_mode_page which allow setting of this feature
	      If yes, set values to disable standby
	       No need to check status since some devices (e.g. flush drives) do not support this function
			Use only if device is not partition		*/
	if (IS_DEVICE(pDevice->DeviceName)) {
		XDEBUG_WARNING_0(0u,"Check and Disable SCSI Standby Time out");
		XtvhdLinux_CheckDisableStandbyTimeout(deviceId);
	}
#endif /* _MSC_VER */
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	if ((XSTATUS_OK != status) && (NULL != pDevice)) {
		if (XTVHD_LINUX_INVALID_FILE_HANDLE != pDevice->File) {
			close(pDevice->File);
			pDevice->File = XTVHD_LINUX_INVALID_FILE_HANDLE ;
		}
	if (XTVHD_LINUX_INVALID_FILE_HANDLE != pDevice->DirectFile) {
			close(pDevice->DirectFile);
			pDevice->DirectFile = XTVHD_LINUX_INVALID_FILE_HANDLE ;
		}
	}
	XDEBUG_LOW_REPORT_1(0u,"Exit: status=0x%x", status);
	return status;
}


/*---------------------------------------------------------------------------*/
XSTATUS XHddLowClose(int deviceId)
/*!<
  \Description: Close low level drive
  \Parameters:
      \- deviceId : in : MSD DeviceId
  \Returns: XSTATUS_OK on success, X_ERROR on error
\*---------------------------------------------------------------------------*/
{
	XSTATUS status = X_ERROR;
	int     res;
	XTVHD_LINUX_DEVICE * pDevice = NULL;
	XDEBUG_DEFINE_FUNC(XHddLowClose);
	XDEBUG_LOW_REPORT_1(0u,"Enter: deviceId=%d",deviceId);

	status = XtvhdLinux_GetDevice(deviceId, &pDevice) ;
	XERR_GO_P(status,XSTATUS_OK);

	res = fsync(pDevice->File);
	XDEBUG_LOW_REPORT_3(0u,"deviceId=%d, fsync File (=%d) %s",
		deviceId,pDevice->File,(res == 0)? "succeed" : "failed, probably disk extracted");
	res = close(pDevice->File);
	XDEBUG_LOW_REPORT_3(0u,"deviceId=%d,close File (=%d) %s",
		deviceId,pDevice->File,(res == 0)? "succeed" : "failed, probably disk extracted");

	pDevice->File = XTVHD_LINUX_INVALID_FILE_HANDLE ;

	res = fsync(pDevice->DirectFile);
	XDEBUG_LOW_REPORT_3(0u,"deviceId=%d,close DirectFile (=%d) %s",
		deviceId,pDevice->DirectFile,(res == 0)? "fsync succeed" : "failed, probably disk extracted");
	res = close(pDevice->DirectFile);
	XDEBUG_LOW_REPORT_3(0u,"deviceId=%d,close DirectFile (=%d) %s",
		deviceId,pDevice->DirectFile,(res == 0)? "succeed" : "failed, probably disk extracted");
	pDevice->DirectFile = XTVHD_LINUX_INVALID_FILE_HANDLE ;

	status = XSTATUS_OK ;
	XERR_GO(!res);	/* for print in case of error */
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"Exit: status=0x%x",status);
	return status;
}

/*---------------------------------------------------------------------------*/
XSTATUS XHddLowFlush(int deviceId)
/*!<
  \Description: Flush all buffers to the disk
  \Parameters:
      \- deviceId : in : MSD DeviceId
  \Returns: XSTATUS_OK on success, X_ERROR on error
\*---------------------------------------------------------------------------*/
{
	XSTATUS status = X_ERROR;
	int     res;
	XTVHD_LINUX_DEVICE *pDevice = NULL;

	XDEBUG_DEFINE_FUNC(XHddLowFlush)

	XDEBUG_HIGH_REPORT_1(0u,"Enter: deviceId=%d",deviceId);
	status = XtvhdLinux_GetDevice(deviceId,&pDevice) ;
	XERR_GO_P(XSTATUS_OK , status);

	res = fsync(pDevice->File);
	if ( 0 != res) {
		status = X_ERROR;
	}

	res = fsync(pDevice->DirectFile);
	XERR_CHECK_RAISE(0 == res,status,X_ERROR);

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	XDEBUG_HIGH_REPORT_1(0u,"Exit: status=0x%x",status);
	return status;
}


/* IO operations are raw - lba is physical address without partition account */
/*---------------------------------------------------------------------------*/
XSTATUS XHddLowRead(int deviceId, XSECTOR lba, void *buffer, XUSHORT count)
/*!<
  \Description: read contiguous sectors
  \Parameters:
      \- deviceId: in : MSD DeviceId
      \- lba     : in : physical address where to start read (without partition account)
      \- buffer  : in : where to read
      \- count   : in : count of sectors to read
  \Returns: XSTATUS_OK on success, X_ERROR on error
\*---------------------------------------------------------------------------*/
{
	return XtvhdLinux_LowIO(deviceId, lba, buffer, count, IO_Read);
}

/*---------------------------------------------------------------------------*/
XSTATUS XHddLowWrite(int deviceId, XSECTOR lba, void *buffer, XUSHORT count)
/*!<
  \Description: write contiguous sectors to disc
  \Parameters:
      \- deviceId	: in : MSD Device ID
      \- lba		: in : physical address where to start write (without partition account)
      \- buffer		: in : RAM address, where from to read
      \- count		: in : count of sectors to write
  \Returns: XSTATUS_OK on success, X_ERROR on error
\*---------------------------------------------------------------------------*/
{
	return XtvhdLinux_LowIO(deviceId, lba, buffer, count, IO_Write);
}

/*---------------------------------------------------------------------------*/
XSTATUS XHddLowErase(int deviceId, XSECTOR lba,  XUSHORT count)
/*!<
  \Description: Not used
  \Parameters:
      \- diskno :
      \- lba :
      \- count :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	return X_ERROR;
}

/*---------------------------------------------------------------------------*/
XSTATUS XHddLowGetSerialNumber(int deviceId, char* pserialno)
/*!<
  \Description: The Disk Serial Number Getter
  \Parameters:
      \- deviceId  : in  : MSD deviceId
      \- pserialno : out : The Disk Serial Number
  \Returns: XSTATUS_OK on success, X_ERROR on error
\*---------------------------------------------------------------------------*/
{
	/* sizeof(*pserialno) should be more than 61 */
	strcpy(pserialno,SERIALNO);
	return XSTATUS_OK;
}


/* */
/*---------------------------------------------------------------------------*/
XBOOL64 XHddLowChkMediaChange(int deviceId)
/*!<
  \Description: check, if Disk was replaced (currently it is always XFALSE)
  \Parameters:
      \- deviceId : in : MSD deviceId
  \Returns: XTRUE, if the Disk was replaced, XFALSE - if is not
\*---------------------------------------------------------------------------*/
{
	return(XFALSE);
}

/*---------------------------------------------------------------------------*/
static ssize_t LowIO(XTVHD_LINUX_DEVICE *pDevice, int file, enum IO_Operation operation, void *buffer, off_t offset, ssize_t  size_asked)
/*!<
  \Description: Do IO on chosen special device file handle (buffered or direct).
  \Parameters:
      \- pDevice		: in : the device to use
      \- file			: in : special device file handle
      \- operation		: in : IO operation to do: IO_Read or IO_Write
      \- buffer			: in : RAM address, where (from) to read/write
      \- offset			: in : byte offset in special device file where to read/write
      \- size_asked		: in : count of bytes to read/write
  \Returns:
\*---------------------------------------------------------------------------*/
{
	ssize_t   size = -1;
	off_t  result;
	int			b_direct = 0;
	XDEBUG_DEFINE_FUNC(LowIO);

	/* this statement is only in order to avoid warning.
		the usual way is to use ARGSUSED_INT, however adding the header file xtvdisk.h to this file
		cauese a lot of error.*/
	b_direct = b_direct;
#ifdef mips
	/* To prevent MIPS RAM cache inconsistency, flush it */
	if(file == pDevice->DirectFile){
		cacheflush(buffer, size_asked, DCACHE);
		b_direct = 1;
	}
#endif /* mips */
	/* Seek to requested lba (Bytes) */
#ifdef XTVSER_WINDOWS_ENVIRONMENT	//MSVC 2012 has lseek implementation. We want ours.
	result = lseek64(file, offset, SEEK_SET);
#else								// in linux we want use lseek as the most robust
	result = lseek(file, offset, SEEK_SET);
#endif
	if ( (-1) != result )	{
		/* do IO */
		if(operation == IO_Read){
			size = read(file, buffer, size_asked);
		} else {
			size = write(file, buffer, size_asked);
		}
	}
	if (size  == -1){
		XDEBUG_ERROR_6(0u,"operation = %d :IO error %d (=%s), deviceId = %lu, seek %s, file handle is %s",
			operation, errno, strerror(errno), pDevice->deviceId,
			( (-1) != result ) ? "OK" : "Fail",
			b_direct ? "Direct" : "Buffered");
		XDEBUG_ERROR_2(0u,"buffer = %p size_asked %lu ", buffer, (unsigned long)size_asked);
	}
	return size;
}
/*---------------------------------------------------------------------------*/
static XSTATUS XtvhdLinux_LowIO(int deviceId, XSECTOR lba, void *buffer, XUSHORT count, enum IO_Operation operation)
/*!<
  \Description: general IO. Choose buffered or direct special device file handle (buffered or direct) and do IO.
				In case of IO error in buffered  special device file handle, try direct one. (See Note)
				It is local function, called from 2 places in this file, so no check operation.
  \Parameters:
      \- deviceId  : in : MSD deviceId
      \- lba       : in : physical address where to start read/write (without partition account)
      \- operation : in : IO operation to do: IO_Read or IO_Write
      \- buffer    : in : RAM address, where (from) to read/write
      \- count     : in : count of sectors to read/write
  \Returns: XSTATUS_OK on success, X_ERROR on error
  \Note:  Buffered  io is done by blocks of 8 or more sectors and has 2 problems:
	1. Before sector write, the block including it is read. If there is a bad sector in block,
		the write will fail because of read failure.
	2. For sector read, the block including it is read. If other sector in block is bad, the read will fail.
	So we try direct IO in case of buffered IO failure.

\*---------------------------------------------------------------------------*/
{
	XSTATUS   status = X_ERROR;
	off_t offset;
	int		  file;
	ssize_t   size, size_asked;
	XTVHD_LINUX_DEVICE * pDevice = NULL;
	XDEBUG_DEFINE_FUNC(XtvhdLinux_LowIO);

	status = XtvhdLinux_GetDevice(deviceId, &pDevice);
	XERR_GO_P(XSTATUS_OK , status);

	XERR_CHECK_RAISE(XtvHDPowerReady(deviceId), status, X_ERROR);

	file = pDevice->File;

	/* chose direct (buffer should be sector aligned and count sufficiently big) or buffered file */
	if(count >=  O_DIRECT_THRESHOLD){
		#ifdef ENABLE_LP64_SUPPORT
		if( !((uintptr_t)buffer % pDevice->SectorSize))
		#else
		if( !((int)buffer % pDevice->SectorSize))
		#endif
		{
			file = pDevice->DirectFile;
		}
		else {
			/* this printout is in an ifndef, as in windows environment buffers are not aligned, so
				O_DIRECT is never used in format for large chunks. This fills the log with this print*/
#ifndef XTVSER_WINDOWS_ENVIRONMENT
			XDEBUG_WARNING_4(0u,"operation = %d: buffer = %p is not sector alligned, preventing Direct IO use, despite count (= %d) >= O_DIRECT_THRESHOLD (= %d)",
				operation, buffer, count, O_DIRECT_THRESHOLD);
#endif
		}
	}
#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
	if (XITS_Get_force_O_DIRECT(pDevice->DeviceName)) {
			file = pDevice->DirectFile;
	}
#endif

	/* The following assignment used to convert the type holds the LBA from ulong to long long, so when multiply by the
	    sector size, there is no overflow */
	offset = lba;
	offset *= pDevice->SectorSize;

	/* The following assignment used to convert the type holds the count from ushort to long long, so when multiply by the
	    sector size, there is no overflow */
	size_asked = count;
	size_asked *= pDevice->SectorSize;
	size = LowIO(pDevice, file, operation, buffer, offset, size_asked);
	if((-1 == size ) && (file != pDevice->DirectFile)){ /* IO error in buffered  special device file, try direct one */
		#ifdef ENABLE_LP64_SUPPORT
		if( !((uintptr_t)buffer % pDevice->SectorSize))
		#else
		if( !((int)buffer % pDevice->SectorSize))
		#endif
		{
			XDEBUG_WARNING_3(0u,"error operation = %d LBA = , " XSECTOR_FORMAT_STRING " %u sectors, trying O_DIRECT", operation, lba, count );
			fsync(file); /* was added in order to avoid mix of buffered write with o_direct write. see CQ745865 */
			file = pDevice->DirectFile;
			size = LowIO(pDevice, file, operation, buffer, offset, size_asked);
		}
	}
	XERR_CHECK_RAISE(-1 != size, status, X_ERROR);
	XERR_CHECK_RAISE(size == size_asked, status, X_ERROR);

	status = XSTATUS_OK ;
XDEBUG_EXIT_POINT
	return status;
}


/*---------------------------------------------------------------------------*/
XSTATUS XHddLnxChangePowerState(int deviceId, XTV_POWER_STATE powerState)
/*!<
  \Description: Send power command to drive via Linux ioctl :

  \Parameters:
	\-DeviceId		: MSD deviceId
	\-powerState	: the requested power State
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XSTATUS status = X_ERROR ;
#ifndef FUSION_MODULE
	int res = 0;
	XTVHD_LINUX_DEVICE * pDevice = NULL;
	int perform_power_save = 1 ;
	XUCHAR opcode = WIN_SLEEPNOW1;

	XDEBUG_DEFINE_FUNC(XHddLnxChangePowerState);
	XDEBUG_LOW_REPORT_2(0u,"Enter: deviceId=%d, powerState=%d",deviceId,powerState);

	status = XtvhdLinux_GetDevice(deviceId, &pDevice);
	XERR_GO_P(XSTATUS_OK , status);

	switch (powerState) {
		case (E_XTV_POWER_STATE_ON):
			XDEBUG_LOW_REPORT_0(0u,"change to POWER_STATE_ON");
			XDEBUG_LOW_REPORT_0(0u,"Need to wakeup drive after sleep");
			status = XtvhdLinux_wakeup_HDD(deviceId);
			PRINT_OR_XERR_GO_NO_DISK(XSTATUS_OK == status);
			perform_power_save = 0 ;
			break;
		case (E_XTV_POWER_STATE_SLEEP):
		case (E_XTV_POWER_STATE_OFF):
			XDEBUG_LOW_REPORT_0(0u,"change to POWER_STATE_OFF");
			if (strncmp(pDevice->DeviceName,"/dev/sd",7)) {  /* check device name start*/
				opcode = WIN_SLEEPNOW1;
			}
			else { /* sda / sdb ... */
                opcode = WIN_STANDBYNOW1;
			}
		break;
		case (E_XTV_POWER_STATE_IDLE):
			XDEBUG_LOW_REPORT_0(0u,"change to POWER_STATE_IDLE");
			opcode = WIN_IDLEIMMEDIATE;
		break;
		case (E_XTV_POWER_STATE_STAND_BY):
			XDEBUG_LOW_REPORT_0(0u,"change to POWER_STATE_STANDBY");
			opcode = WIN_STANDBYNOW1;
		break;
		case (E_XTV_POWER_STATE_ERROR):
			XDEBUG_LOW_REPORT_0(0u,"Power State not valid POWER_STATE_ERROR");
			break;
		case (E_XTV_POWER_STATE_TRANSITION):
			XDEBUG_LOW_REPORT_0(0u,"Power State not valid POWER_STATE_TRANSITION");
			break ;
	}
	if (perform_power_save) {
		/* the spindown operation by-pass liunx so we're responsible to flush linux buffer */
		XDEBUG_LOW_REPORT_0(0u,"Change to power save modes: Flush buffers first.");
		fsync (pDevice->File);                       					/* flush buffers */
		res = ioctl(pDevice->File, BLKFLSBUF, NULL);       	/* do the flushing again at disk level */
		if(res == 0) {
			res = ioctl(pDevice->File, HDIO_DRIVE_CMD, NULL);  		/* await completion */
		}
		/* EINVAL is allwed here as not all kernels supports  HDIO_DRIVE_CMD, NULL (CQ604597)   */
		XERR_CHECK_RAISE((0 == res || errno == EINVAL), status, X_ERROR);
		status = XtvhdLinux_spindown_HDD(deviceId, opcode);
		XERR_GO(XSTATUS_OK == status);
	}
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	if((res < 0)&&(errno != EINVAL)){
		XDEBUG_ERROR_2(0u," HDIO_DRIVE_CMD ioctl error %d (=%s)",
						errno, strerror(errno));
	}
#else /* FUSION_MODULE */
	status = XSTATUS_OK;
#endif

	return status;
}

/*---------------------------------------------------------------------------*/
static XSTATUS XtvhdLinux_FindDevice(MSD_DEVICE_ID deviceId, XTVHD_LINUX_DEVICE ** pDevice)
/*!<
	\Description: Get the device object which is pointed to by deviceId

	\Parameters:
		\- deviceId : in : deviceID
		\- pDevice	: out: the device object

	\Returns: XSTATUS XSTATUS_OK iff the operation succeeded.
\*---------------------------------------------------------------------------*/
{
	int idx ;
	XSTATUS status = X_ERROR;
	XDEBUG_DEFINE_FUNC(XtvhdLinux_FindDevice);
	for (idx=0; idx < MAX_NUM_DISKS;++idx) {
		if (XtvhdLinuxDevices[idx].deviceId == deviceId) {
			*pDevice = &XtvhdLinuxDevices[idx];
			break;
		}
	}
	XERR_GO(idx < MAX_NUM_DISKS);
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	return status ;
}

/*---------------------------------------------------------------------------*/
static XSTATUS XtvhdLinux_GetDevice(MSD_DEVICE_ID deviceId, XTVHD_LINUX_DEVICE ** pDevice)
/*!<
	\Description: Get the device object which is pointed to by deviceId

	\Parameters:
		\- deviceId : in : deviceID
		\- pDevice	: out: the device object

	\Returns: XSTATUS XSTATUS_OK iff the operation succeeded.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XtvhdLinux_GetDevice);
	ASSERT_OR_PRINT_NO_DISK(INVALID_DEVICE_ID != deviceId);
	return XtvhdLinux_FindDevice(deviceId,pDevice);
}




XSTATUS XtvfsDrivers_ConnectDeviceDefault(char *deviceName)
{
	XSTATUS status = X_ERROR;
	MSD_DEVICE_ID deviceId;
	XTVHD_LINUX_DEVICE * pDevice = NULL;
	XDEBUG_DEFINE_FUNC(XtvfsDrivers_ConnectDeviceDefault);

	status = MSD_DeviceConnectedByName(XtvfsDrivers_GetPrimaryDriverId(),deviceName, &deviceId);
	XERR_GO_P(XSTATUS_OK,status);

	status = XtvhdLinux_FindDevice(INVALID_DEVICE_ID,&pDevice);
	XERR_GO_P(status,XSTATUS_OK);

	pDevice->deviceId = deviceId ;
	strncpy(pDevice->DeviceName, deviceName, sizeof(pDevice->DeviceName)-1);
	pDevice->DeviceName[sizeof(pDevice->DeviceName)-1] = '\0';
	pDevice->DirectFile = XTVHD_LINUX_INVALID_FILE_HANDLE;
	pDevice->File = XTVHD_LINUX_INVALID_FILE_HANDLE;
	pDevice->SectorSize = 512;

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	return status ;
}

XSTATUS XtvfsDrivers_DisconnectDeviceDefault(MSD_DEVICE_ID devId)
{
	XSTATUS status ;
	XTVHD_LINUX_DEVICE * pDevice = NULL;
	XDEBUG_DEFINE_FUNC(XtvfsDrivers_DisconnectDevice);

	status = XtvhdLinux_GetDevice(devId,&pDevice);
	XERR_GO_P(status,XSTATUS_OK);
	pDevice->deviceId = INVALID_DEVICE_ID ;

	status = MSD_DeviceDisconnected(devId);
	XERR_GO_P(status,XSTATUS_OK);

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	return status ;
}


#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE
#define INVALID_THREAD_ID 0xFFFFFFFF
#define LUT_SIZE 256
/*---------------------------------------------------------------------------*/
int XTV_OS_PriorityGet(unsigned long task)
/*!<
  \Description: Get task priority
  \Parameters:
      \- task : in : task ID
  \Returns: on success: task priority
			on error: ORIGINAL_PRIORITY.
\*---------------------------------------------------------------------------*/
{
	struct sched_param param;
	int policy;
	int ret = 0, priority = ORIGINAL_PRIORITY;
	unsigned long thread_id = 0;
	extern pthread_t gTaskIdLUT[LUT_SIZE];
	XDEBUG_DEFINE_FUNC(XTV_OS_PriorityGet);

	XERR_GO(task < LUT_SIZE);

	thread_id = gTaskIdLUT[task];
	/* can be INVALID_THREAD_ID for the main thread as it is not created by the porting layer */

#ifndef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
	/* When testing XTVFS, since we don't use the porting layer, so we get an invalid
	 * thread_id, and we don't want to see an unnecessary error message.  */
	XERR_GO(INVALID_THREAD_ID != thread_id );
#endif
	if (INVALID_THREAD_ID != thread_id) {
 		ret = pthread_getschedparam ((pthread_t)thread_id, &policy, &param);

  		XERR_GO_P( ret,  0 );

		priority = param.sched_priority;
	}


XDEBUG_EXIT_POINT
	if((priority == ORIGINAL_PRIORITY) && (INVALID_THREAD_ID != thread_id )){
		XDEBUG_WARNING_2(0U,"task = %lu, thread_id = %lu",task,thread_id);
		if ( ret != 0) {
			XDEBUG_WARNING_1(0U, " error: %s.\n",
				   ((ret==ESRCH)?("Invalid/Terminated thread"):((ret==EFAULT)?("Memory error "):("Unknown error"))));
		}
		XDEBUG_ASSERT(priority != ORIGINAL_PRIORITY);
	}
	return priority;
}

/*---------------------------------------------------------------------------*/
void PrioritySet(unsigned long task, int priority)
/*!<
  \Description: Set task priority
  \Parameters:
      \- task : in : task ID
      \- priority : in: task priority
\*---------------------------------------------------------------------------*/
{
	struct sched_param param;
	int	policy, ret;
	unsigned long thread_id;
	extern pthread_t gTaskIdLUT[256];

	thread_id = gTaskIdLUT[task];
	if (INVALID_THREAD_ID != thread_id) {
		if ((ret = pthread_getschedparam ((pthread_t)thread_id, &policy, &param)) == 0) {
			/* sched_priority will be the priority of the thread */
			param.sched_priority = priority;
			/* scheduling parameters of target thread */
			pthread_setschedparam((pthread_t)thread_id, policy, &param);
		}
	}
}

/*---------------------------------------------------------------------------*/
int XTV_OS_PriorityHigher(int priority1, int priority2)/* priority1 higher then priority2 */
/*!<
  \Description: Check, which priority is higher
  \Parameters:
      \- priority1 :
      \- priority2 :
  \Returns:
  1 if priority1 higher then priority2
  0 else
\*---------------------------------------------------------------------------*/
{
	return (priority1 > priority2);
}

#endif /* 0 */

/*===========================================================================*/
/** @brief This function allows the caller to specify the ATA command to be sent to the disk drive.
	The command can be executed synchronously only.
	When using a synchronous call, results are returned in the XHddLow_ATA_Cmd structure.

	<b>Mode Byte (#XHDDLOW_ATA_CMD::ata_cmd_mode) </b> @n
	The mode byte defines the expected behavior for the ATA command for the driver.
	It is the client's responsibility to send a valid mode. The valid combinations of mode are:
	-# F_ATA_FLAGS_DATA_IN_CMD = Read data from HDD
	-# F_ATA_FLAGS_DATA_IN_CMD + F_ATA_FLAGS_48BIT_CMD = Read data with extended addressing mode
	-# F_ATA_FLAGS_DATA_OUT_CMD = Write data to HDD
	-# F_ATA_FLAGS_DATA_OUT_CMD + F_ATA_FLAGS_48BIT_CMD = Write data with extended addressing mode
	- Same as 1-4 + F_ATA_FLAGS_DMA_CMD = Use DMA transfer for data
	- Same as 1-4 + F_ATA_FLAGS_STREAM_CMD = The op code referring to thestreaming command
	- Same as 1-4 + F_ATA_FLAGS_STREAM_CMD + F_ATA_FLAGS_DMA_CMD = Use DMA transfer for the streaming command
	- none  = No data transfer
	- F_ATA_FLAGS_48BIT_CMD = No data transfer with extended addressing mode, i.e., ReadVerify EXT

	@note LBA mode is defined by bit 6 in the head register of the primary ()current register set.

	@section extaddr Extended Addressing
	When extended addressing mode is specified (mode flags in *pATACmd), the driver is expected to read and write the following register in the extended (previous) register set:
	- #XHDDLOW_ATA_REGS::FeaturesErr
	- #XHDDLOW_ATA_REGS::SectorCount
	- #XHDDLOW_ATA_REGS::Sector
	- #XHDDLOW_ATA_REGS::CylinderLow
	- #XHDDLOW_ATA_REGS::CylinderHigh

    @param [in] deviceId  The number identifying the hard disk drive
    @param [in,out] pATACmd Pointer to the structure containing the register values for the command
    @param [in] pBuf  Pointer to the data buffer that will be used for ATA commands that requires transfer of data
    @param [in] BufSize   The size of the data buffer. The amount of data to be transferred is implied by the ATA command and its parameters. The length allows the driver to make sure it will not override the buffer size in case of an error.
    @param [out] pResultSize Pointer to variable to actual bytes transferred. pResultSize value should be zero for non-data commands.
    @param [in] pcb Pointer to callback function


     @return   Status of command execution@n  See expected values in @ref suberr.
	@note ATA error is not an operation failure. In case of ATA error, status should be XSTATUS_OK.
*/
XSTATUS XHddLowExecATACommand(int deviceId,
	XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,
	unsigned int BufSize,
	unsigned int *presultSize,
	XHddLow_ATA_finished_cb_ptr pcb)
{
	XSTATUS 				status = X_ERROR;
	XTVHD_LINUX_DEVICE 		*pDevice;
	int						res = -1;
	XDEBUG_DEFINE_FUNC(XHddLowExecATACommand);

	XDEBUG_LOW_REPORT_6(0u,"Enter: deviceId = %d, pATACmd = 0x%p, pBuf = 0x%p, BufSize=%u, ATA opcode=0x%x, ATA feature=0x%x",
						deviceId, pATACmd, pBuf,BufSize, pATACmd->pATARegs->CmdStat, pATACmd->pATARegs->FeaturesErr);
	ARGSUSED_INT(res);

	/* asyncrounous operation not supportted */
	XERR_CHECK_RAISE(pcb == NULL,status,XSTATUS_PARAM_ERROR);

	/* WIN_ = ATA/ATAPI Commands pre T13 Spec */
		status = XtvhdLinux_GetDevice(deviceId, &pDevice);
		XERR_GO_P(status, XSTATUS_OK);
#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
	/* testing: if ATA is not supprtted exit with wrror */
	XERR_CHECK_RAISE(!XITS_is_ATA_support_blocked(pDevice->DeviceName), status, X_ERROR);

	/* to ensure bad sector will be read from the disk. CQ1073077 */
	if (XtvhdLinux_isCreateBadSectorCommand(pATACmd, pBuf)){
		res = system("sync; echo 3 > /proc/sys/vm/drop_caches");
		XDEBUG_LOW_REPORT_1(0u,"clean caches, res = %d", res);
	}
#endif
		/* /dev/hda: use full ATA pass-through (TASKFILE) or partial (DRIVE_CMD)  */
		if (strncmp(pDevice->DeviceName,"/dev/sd",7)) {  /* check device start name */
			XDEBUG_LOW_REPORT_0(0u,"try DRIVE_TASKFILE");
			status = XtvhdLinux_ExecATA_ioctl_TASKFILE(deviceId, pATACmd, pBuf, BufSize, presultSize);
			if (status!=XSTATUS_OK){
				XDEBUG_LOW_REPORT_0(0u,"try DRIVE_CMD");
				status = XtvhdLinux_ExecATA_ioctl_DRIVE(deviceId, pATACmd, pBuf, BufSize);
			}
		}
		else {
			/* /dev/sda: use SCSI to ATA pass-through */
			XDEBUG_LOW_REPORT_0(0u,"try SAT");
			status = XtvhdLinux_ExecATA_ioctl_SGIO_SAT(deviceId, pATACmd, pBuf, BufSize, presultSize);
/* JM and ATACB are currently for test support only (e.g cunit, xtvfs_utils) */
#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
			if (status!=XSTATUS_OK){
				XDEBUG_LOW_REPORT_0(0u,"try JM");
				status = XtvhdLinux_ExecATA_ioctl_SGIO_JM(deviceId, pATACmd, pBuf, BufSize, presultSize);
			}
			if (status!=XSTATUS_OK) {
				XDEBUG_LOW_REPORT_0(0u,"try ATACB");
				status = XtvhdLinux_ExecATA_ioctl_SGIO_ATACB(deviceId, pATACmd, pBuf, BufSize, presultSize);
			}
#endif
		}
	XERR_GO_P(status, XSTATUS_OK);
	status = XSTATUS_OK;

XDEBUG_EXIT_POINT
	/* At this point we will get ATA registers value only on error.
	     So we will check that ATA status is valid (0x50 or 0x51) and only then print teh values */
	if ((pATACmd->pATARegs->CmdStat & 0xfe) == 0x50) {
		/* ATA status is valid (= 0x50 or 0x51) */
		XDEBUG_LOW_REPORT_3(0u,"Exit: status = %d, ATA status=0x%x, ATA err=0x%x", status, pATACmd->pATARegs->CmdStat, pATACmd->pATARegs->FeaturesErr);
	}
	else {
		XDEBUG_LOW_REPORT_1(0u,"Exit: status = %d, no registers value", status);
	}
	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief This function Implements ATA pass through via the HDIO_DRIVE_CMD ioctl service.
	It implements partial ATA pass through feature: SMART and NOP commands only.
	It supports PIO transfer for address less commands (smart etc.) only.
    @param [in] deviceId  The number identifying the hard disk drive
    @param [in,out] pATACmd Pointer to the structure containing the register values for the command
    @param [in] pBuf  Pointer to the data buffer that will be used for ATA commands that requires transfer of data
    @param [in] BufSize   The size of the data buffer. The amount of data to be transferred is implied
	by the ATA command and its parameters. The length allows the driver to make sure it will not override
	the buffer size in case of an error.

     @return   Status of command execution
*/
static XSTATUS XtvhdLinux_ExecATA_ioctl_DRIVE(MSD_DEVICE_ID deviceId,
	XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,
	unsigned int BufSize)
{
	XSTATUS status = X_ERROR ;
	XTVHD_LINUX_DEVICE * pDevice = NULL;
	XUCHAR *args = NULL;
	int res = 0;
	unsigned long xferSize = 0;

 	XDEBUG_DEFINE_FUNC(XtvhdLinux_ExecATA_ioctl_DRIVE);

	/* HDIO_DRIVE_CMD doesnt seem to work with 48bit command and SCT-long-access commands
	     note: in order to avoid long access command we disable all SCT commands
	     (if other SCT command will be used in future - this condition should be change accordingly)
	*/
	if ((XtvhdLinux_is48BitCommand(pATACmd))||(XtvhdLinux_isSCTCommand(pATACmd))){
		XDEBUG_ERROR_0(0u,"HDIO_DRIVE_CMD is not supported for 48 bit command / SCT long access command");
		status = XSTATUS_NOT_AVAILABLE;
		XERR_GO_P(XSTATUS_OK , status);
	}
	status = XtvhdLinux_GetDevice(deviceId, &pDevice);
	XERR_GO_P(XSTATUS_OK , status);
	if ((pATACmd->ata_cmd_mode & F_ATA_FLAGS_DATA_OUT_CMD)
		|| (pATACmd->ata_cmd_mode & F_ATA_FLAGS_DATA_IN_CMD)) {
		xferSize = 512 * pATACmd->pATARegs->SectorCount;
		XERR_CHECK_RAISE((BufSize>= xferSize), status, XSTATUS_PARAM_ERROR);
	}
	args = (unsigned char*)malloc(xferSize+4);
	XERR_CHECK_RAISE(args,status,XSTATUS_NOT_AVAILABLE);

	args[0] = pATACmd->pATARegs->CmdStat;
	/* handling SMART commands or read verify */
	/*	task_ioreg_t command;
		task_ioreg_t sector_number;
		task_ioreg_t feature;
		task_ioreg_t sector_count;
	*/
	args[1] = pATACmd->pATARegs->Sector;
	args[2] = pATACmd->pATARegs->FeaturesErr;
	args[3] = pATACmd->pATARegs->SectorCount;
	if (pATACmd->ata_cmd_mode & F_ATA_FLAGS_DATA_OUT_CMD) {
		memcpy(&args[4],pBuf,xferSize);
	}
	res = ioctl(pDevice->File, HDIO_DRIVE_CMD, args);
	XERR_CHECK_RAISE(res != -1, status, XSTATUS_ERROR);

	pATACmd->pATARegs->CmdStat = args[0];
	pATACmd->pATARegs->FeaturesErr = args[2];

	if ((pATACmd->pATARegs->CmdStat & ATA_ERR_BIT) != 0) { /* ATA error */
		XDEBUG_ERROR_2(0u,"ATA cmd failed status=0x%x, err=0x%x",pATACmd->pATARegs->CmdStat,
								pATACmd->pATARegs->FeaturesErr);
		/* we only print error and not return error because the API of ATA pass through
		    does not consider ATA error as an error for return status purpose. */
	}
	else if ((pATACmd->ata_cmd_mode & F_ATA_FLAGS_DATA_IN_CMD)) { /* if read command */
		memcpy(pBuf,&args[4],xferSize);
	}
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	if(res == -1){
		XDEBUG_ERROR_3(0u,"HDIO_DRIVE_CMD (cmd=0x%x) ioctl error %d (=%s)",
						args[0], errno, strerror(errno));
	}
	if(args){
		free(args);
	}
	return status;
}


/*===========================================================================*/
/** @brief This function Implements ATA pass through via the HDIO_TASKFILE_CMD ioctl service.
	It implements full ATA pass through feature.
    @param [in] deviceId  The number identifying the hard disk drive
    @param [in,out] pATACmd Pointer to the structure containing the register values for the command
    @param [in] pBuf  Pointer to the data buffer that will be used for ATA commands that requires transfer of data
    @param [in] BufSize   The size of the data buffer. The amount of data to be transferred is implied by the ATA command and its parameters. The length allows the driver to make sure it will not override the buffer size in case of an error.
    @param [out] pResultSize Pointer to variable to actual bytes transferred. pResultSize value should be zero for non-data commands.

     @return   Status of command execution@n  See expected values in @ref suberr.
*/
static XSTATUS XtvhdLinux_ExecATA_ioctl_TASKFILE(MSD_DEVICE_ID deviceId,
	XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,
	unsigned int BufSize,
	unsigned int *presultSize)
{
	unsigned long reqSize, xferSize;
	int res = 0;
	clock_t start_time1, stop_time1;
    unsigned char *task = 0;
    ide_task_request_t *reqtask;
	XSTATUS status = X_ERROR ;
	XTVHD_LINUX_DEVICE * pDevice = NULL;

 	XDEBUG_DEFINE_FUNC(XtvhdLinux_ExecATA_ioctl_TASKFILE);

	status = XtvhdLinux_GetDevice(deviceId, &pDevice);
	XERR_GO_P(XSTATUS_OK , status);

	*presultSize = 0;

	/* find the required tdata ransfer size */
	xferSize = 0;
	if ((pATACmd->ata_cmd_mode & F_ATA_FLAGS_DATA_OUT_CMD)
		|| (pATACmd->ata_cmd_mode & F_ATA_FLAGS_DATA_IN_CMD))
	{

		xferSize = 512 * pATACmd->pATARegs->SectorCount;
	    if (pATACmd->ata_cmd_mode & F_ATA_FLAGS_48BIT_CMD) {
			xferSize += ((512*pATACmd->pATARegsExt->SectorCount)<<8);
			if (pATACmd->pATARegsExt->SectorCount) {
				XDEBUG_WARNING_1(0u,"Big transfer size = %lu", xferSize);
			}
	    }
		XERR_CHECK_RAISE((BufSize>= xferSize), status, XSTATUS_PARAM_ERROR);
	}
	/* allocate the required buffer as per Linux requirments */
	reqSize = sizeof(ide_task_request_t) + xferSize;
	task = (unsigned char*)malloc(reqSize);
	XERR_CHECK_RAISE(task,status,XSTATUS_NOT_AVAILABLE);

	reqtask=(ide_task_request_t *) task;
	/* init ide_task_request_t structure */
	memset(reqtask, 0, sizeof(ide_task_request_t));
	/* if it is write comand copy teh data */
	if (pATACmd->ata_cmd_mode & F_ATA_FLAGS_DATA_OUT_CMD) {
		memcpy(task+sizeof(ide_task_request_t),pBuf,xferSize);
	}
	/* Set flags and sizes for ide_task_request_t */
	XtvhdLinux_ATA_Exec_Flags2Lnx(pATACmd, reqtask, xferSize);
	/* Set ATA registers in ide_task_request_t */
	XtvhdLinux_ATAregs2Lnx(pATACmd, reqtask);
	/* execute teh command */
	start_time1 =  clock();
	res = ioctl(pDevice->File, HDIO_DRIVE_TASKFILE, task);
	stop_time1 =  clock();

	if ((stop_time1 - start_time1)/1000 > 500) {
		/* more than 0.5 seconds */
		XDEBUG_WARNING_2(0u,"ioctl status =%d, time=%ld mili seconds ",
						res, (stop_time1 - start_time1)/1000 );
	}
	XERR_CHECK_RAISE(res != -1, status, XSTATUS_ERROR);
	/* get register values from ide_task_request_t */
	XtvhdLinux_ATAregs2Exec(pATACmd, reqtask);

	/* ioctl perfomred OK, now cheak ATA return status */
	if ((pATACmd->pATARegs->CmdStat & ATA_ERR_BIT) != 0) { /* ATA error */
		XDEBUG_ERROR_2(0u,"ATA cmd failed status=0x%x, err=0x%x",pATACmd->pATARegs->CmdStat,
								pATACmd->pATARegs->FeaturesErr);
		/* we only print error and not return error because the API of ATA pass through
		    does not consider ATA error as an error for return status purpose. */
	}
	else {
		/* ATA command endded OK and If it was a read, get the data */
		if (pATACmd->ata_cmd_mode & F_ATA_FLAGS_DATA_IN_CMD) {
			memcpy(pBuf,task+sizeof(ide_task_request_t),xferSize);
			*presultSize = BufSize;
		}
	}

	status = XSTATUS_OK;

XDEBUG_EXIT_POINT
	if(task){
		free(task);
	}
	if (res == -1) 	{
		XDEBUG_ERROR_2(0u,"HDIO_DRIVE_TASKFILE ioctl failed error %d (=%s)",
						errno, strerror(errno));
		/*
		    note: some old kernels might lack CONFIG_IDE_TASK_IOCTL support for their device
				and therefore HDIO_DRIVE_TASKFILE will fail with errno = EINVAL
		*/
		if (errno == EINVAL){
			XDEBUG_ERROR_0(0u,"HDIO_DRIVE_TASKFILE is not supported for this device");
			status = XSTATUS_NOT_AVAILABLE;
		}
	}
	return status;
}

static void XtvhdLinux_ATAregs2Lnx(XHDDLOW_ATA_CMD *pATACmd, ide_task_request_t *reqtask)
{
	reqtask->in_flags.b.error_feature = 1;
	reqtask->in_flags.b.sector = 1;
	reqtask->in_flags.b.nsector = 1;
	reqtask->in_flags.b.lcyl = 1;
	reqtask->in_flags.b.hcyl = 1;
	reqtask->in_flags.b.select = 1;
	reqtask->in_flags.b.status_command = 1;

	reqtask->io_ports[1] = pATACmd->pATARegs->FeaturesErr;
	reqtask->io_ports[2] = pATACmd->pATARegs->SectorCount;
	reqtask->io_ports[3] = pATACmd->pATARegs->Sector;
	reqtask->io_ports[4] = pATACmd->pATARegs->CylinderLow;
	reqtask->io_ports[5] = pATACmd->pATARegs->CylinderHigh;
	reqtask->io_ports[6] = pATACmd->pATARegs->Head;
	reqtask->io_ports[7] = pATACmd->pATARegs->CmdStat;

	reqtask->out_flags.b.error_feature = 1;
	reqtask->out_flags.b.sector = 1;
	reqtask->out_flags.b.nsector = 1;
	reqtask->out_flags.b.lcyl = 1;
	reqtask->out_flags.b.hcyl = 1;
	reqtask->out_flags.b.select = 1;
	reqtask->out_flags.b.status_command = 1;

	if (pATACmd->ata_cmd_mode & F_ATA_FLAGS_48BIT_CMD) {
	  /* extended address command */
		reqtask->in_flags.b.error_feature_hob = 1;
		reqtask->in_flags.b.sector_hob = 1;
		reqtask->in_flags.b.nsector_hob = 1;
		reqtask->in_flags.b.lcyl_hob = 1;
		reqtask->in_flags.b.hcyl_hob = 1;

		reqtask->out_flags.b.error_feature_hob = 1;
		reqtask->out_flags.b.sector_hob = 1;
		reqtask->out_flags.b.nsector_hob = 1;
		reqtask->out_flags.b.lcyl_hob = 1;
		reqtask->out_flags.b.hcyl_hob = 1;

		reqtask->data_phase   |= TASKFILE_48;
		reqtask->hob_ports[1] = pATACmd->pATARegsExt->FeaturesErr;
		reqtask->hob_ports[2] = pATACmd->pATARegsExt->SectorCount;
		reqtask->hob_ports[3] = pATACmd->pATARegsExt->Sector;
		reqtask->hob_ports[4] = pATACmd->pATARegsExt->CylinderLow;
		reqtask->hob_ports[5] = pATACmd->pATARegsExt->CylinderHigh;
	}
	return;
}

static void XtvhdLinux_ATAregs2Exec(XHDDLOW_ATA_CMD *pATACmd, ide_task_request_t *reqtask)
{
	pATACmd->pATARegs->FeaturesErr	= reqtask->io_ports[1];
	pATACmd->pATARegs->SectorCount	= reqtask->io_ports[2];
	pATACmd->pATARegs->Sector		= reqtask->io_ports[3];
	pATACmd->pATARegs->CylinderLow 	= reqtask->io_ports[4];
	pATACmd->pATARegs->CylinderHigh	= reqtask->io_ports[5];
	pATACmd->pATARegs->Head			= reqtask->io_ports[6];
	pATACmd->pATARegs->CmdStat		= reqtask->io_ports[7];

	if (pATACmd->ata_cmd_mode & F_ATA_FLAGS_48BIT_CMD) {
	  /* extended address command */
		pATACmd->pATARegsExt->FeaturesErr	= reqtask->hob_ports[1];
		pATACmd->pATARegsExt->SectorCount	= reqtask->hob_ports[2];
		pATACmd->pATARegsExt->Sector		= reqtask->hob_ports[3];
		pATACmd->pATARegsExt->CylinderLow	= reqtask->hob_ports[4];
		pATACmd->pATARegsExt->CylinderHigh	= reqtask->hob_ports[5];
	}
}

static void XtvhdLinux_ATA_Exec_Flags2Lnx(XHDDLOW_ATA_CMD *pATACmd, ide_task_request_t *reqtask, unsigned long xferSize)
{
	int flags;

	flags=pATACmd->ata_cmd_mode;
	if (flags & F_ATA_FLAGS_DATA_OUT_CMD) {
		reqtask->out_size = xferSize;
		reqtask->in_size = 0;
		if (flags & F_ATA_FLAGS_DMA_CMD) {
			reqtask->data_phase      = TASKFILE_OUT_DMA;
		}
		else  {
			reqtask->data_phase      = TASKFILE_OUT;
		}
		reqtask->req_cmd         = IDE_DRIVE_TASK_OUT;
	}
	else if (flags & F_ATA_FLAGS_DATA_IN_CMD) {
		reqtask->out_size = 0;
		reqtask->in_size = xferSize;
		if (flags & F_ATA_FLAGS_DMA_CMD) {
			reqtask->data_phase      = TASKFILE_IN_DMA;
		}
		else  {
			reqtask->data_phase      = TASKFILE_IN;
		}
		reqtask->req_cmd         = IDE_DRIVE_TASK_IN;
	}
	else {
		reqtask->out_size = 0;
		reqtask->in_size = 0;
		reqtask->data_phase      = TASKFILE_NO_DATA;
		reqtask->req_cmd         = IDE_DRIVE_TASK_NO_DATA;
	}

}

static XSTATUS XtvhdLinux_ExecATA_ioctl_SGIO_SAT(MSD_DEVICE_ID deviceId, 	XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,	unsigned int BufSize, 	unsigned int *presultSize)
{
	XSTATUS status = X_ERROR;
	unsigned char cdb[SCSI_SAT16_LEN];
	unsigned char sb[SENSE_BYTES_LEN];
	__u64 lba64;
 	XDEBUG_DEFINE_FUNC(XtvhdLinux_ExecATA_ioctl_SGIO_SAT)

	XERR_GO(pATACmd && pATACmd->pATARegs);
	XtvhdLinux_ATAregs2SCSI_SAT(pATACmd, cdb);
	XtvhdLinux_ATAregs2lba64(pATACmd, &lba64);
    status = XtvhdLinux_SCSI_Command(deviceId, cdb, sb, pATACmd->ata_cmd_mode, lba64, pBuf, BufSize, presultSize);
	XERR_GO(status == XSTATUS_OK);
	XtvhdLinux_sb2ATAregs(pATACmd, sb);

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	return status;
}

/*
	By default Seagate USB drive has 5 min Standby Timeout.
	Configure disc with no Standby Timeout (only for Seagate USB adapter,
	for others we hope that no effect)
	It is done by sending MODE SELECT SCSI command with power condition mode page
*/
static XSTATUS XtvhdLinux_CheckDisableStandbyTimeout(MSD_DEVICE_ID deviceId)
{
	XSTATUS			status;
	unsigned char 	cmd[6] = {0}; 		/* points to command to perform */
	int 			flags;  	  	/* Indicationg if the command is read, write or no data
									It uses  F_ATA_CMD_MODE_FLAGS: F_ATA_FLAGS_DATA_OUT_CMD or F_ATA_FLAGS_DATA_IN_CMD */
	int real_life_page_length;
	void *ptr;
	POWER_CONDITION_MODE_PAGE *power_condition_mode_page;
	unsigned char sb[SENSE_BYTES_LEN];
 	XDEBUG_DEFINE_FUNC(XtvhdLinux_CheckDisableStandbyTimeout)

/*
	Check if power condition mode page  is supported by the SCSI device.
	It is done by sending MODE SENSE SCSI command with power condition mode page
*/
	XDEBUG_LOW_REPORT_0(0u,"Check if Power Condition page is supported");
	memset(s_buff,0,MAX_POWER_CONDITION_MODE_PAGE_SIZE);	/* prepare buffer for payload 100 should be enough considering that AD uses 44 bytes and segate 16*/
	ptr = (void *)s_buff;
	power_condition_mode_page = ptr;
	cmd[0] = MODE_SENSE;
	/* A DBD bit set to one specifies that the device server shall not return any block descriptors in the returned MODE SENSE data. */
	cmd[1] = DBD_BIT; /* we are sure that no block descriptor will be send*/
	cmd[2] = POWER_CONDITION_MODE_PAGE_CODE;			/*	page code */
	cmd[4] = MAX_POWER_CONDITION_MODE_PAGE_SIZE;		   /* ALLOCATION LENGTH */

	flags = F_ATA_FLAGS_DATA_IN_CMD;	/* SCSI protocol uses read operation to read configuration data. The size can be any size and is returned as part of the data */
	status = XtvhdLinux_SCSI_Command(deviceId, cmd, sb, flags, 0,
					(char *)power_condition_mode_page, MAX_POWER_CONDITION_MODE_PAGE_SIZE, 0);
	XERR_GO_P(XSTATUS_OK , status);
	XERR_CHECK_RAISE_P(POWER_CONDITION_MODE_PAGE_CODE ,  MODE_PAGE_CODE_MASK(power_condition_mode_page->ps_spf_page_code), status, XSTATUS_ERROR);
	/* page is supported */
	/* send mode select command */
	real_life_page_length = power_condition_mode_page->page_length;
	XDEBUG_LOW_REPORT_1(0u,"Power Condition page is supported, page length is %d", real_life_page_length);
	XDEBUG_LOW_REPORT_0(0u,"Disable standby timer");
	cmd[0] = MODE_SELECT;
    cmd[1] = 0x11; 			/*  PF | SP bits */
	cmd[2] = 0;
    cmd[4] = real_life_page_length + 6; /* data length = page length + 2 preceding bytes + header size=4 */

	/* we have the page in the memory, now we need to change some fields i.e disable timers */
	power_condition_mode_page->ps_spf_page_code = POWER_CONDITION_MODE_PAGE_CODE;  /* zero extra bits */
	/* value of zero means disable standby timer */
	power_condition_mode_page->reserved = 0;
	power_condition_mode_page->idle_standby = 0;
	/* other fields remains as is */
	flags = F_ATA_FLAGS_DATA_OUT_CMD;	/* SCSI protocol uses read operation to read configuration data. The size can be any size and is returned as part of the data */
	status = XtvhdLinux_SCSI_Command(deviceId, cmd, sb, flags, 0,
		 			(char *)power_condition_mode_page, cmd[4], 0);
	XERR_GO_P(XSTATUS_OK , status);

XDEBUG_EXIT_POINT
	return status;
}


/*
	Calls the INQUIRY SCSI command and prints the manufacturer name and the device model.
	Very useful for debugging. Very small overhead (just transferring the command and the Inquiry data
*/
static XSTATUS XtvhdLinux_SCSI_INQUIRY(MSD_DEVICE_ID deviceId)
{
	XSTATUS			status;

#if defined(FUSION) || defined(_MSC_VER)
	/* This function is not supported for Fusion, nor PC */
	status = XSTATUS_ERROR;
#else
	unsigned char 	cmd[6] = {0}; 		/* points to command to perform */
	int 			flags;  	/* Indication if the command is read, write or no data
									It uses  F_ATA_CMD_MODE_FLAGS: F_ATA_FLAGS_DATA_OUT_CMD or F_ATA_FLAGS_DATA_IN_CMD */
	unsigned char sb[SENSE_BYTES_LEN];
	char tmp;

	XDEBUG_DEFINE_FUNC(XtvhdLinux_SCSI_INQUIRY)

	cmd[0] = INQUIRY;
	cmd[4] = 100;		   /* additional data length */

	memset(s_buff,0,100);

	flags = F_ATA_FLAGS_DATA_IN_CMD;	/* SCSI protocol uses read operation to read configuration data. The size can be any size and is returned as part of the data */
	status = XtvhdLinux_SCSI_Command(deviceId, cmd, sb, flags, 0, (char *)&s_buff, 100, 0);
	XERR_GO_P(XSTATUS_OK , status);
	/* print vendor + drive information */
	tmp = s_buff[VENDOR_OFFSET_END];  /* end of string */
	s_buff[VENDOR_OFFSET_END] = 0;  /* end of string */
	XDEBUG_ERROR_1(0u,"Vendor = %s", &s_buff[VENDOR_OFFSET]);
	s_buff[VENDOR_OFFSET_END] = tmp;

	tmp = s_buff[PRODUCT_OFFSET_END];  /* end of string */
	s_buff[PRODUCT_OFFSET_END] = 0;  /* end of string */
	XDEBUG_ERROR_1(0u,"Product = %s", &s_buff[PRODUCT_OFFSET]);
	s_buff[PRODUCT_OFFSET_END] = tmp;

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
#endif

	return status;
}


/* send SCSI command */
static XSTATUS XtvhdLinux_SCSI_Command(
	MSD_DEVICE_ID deviceId, 	/* Device Identification Number. */
	unsigned char 	*cdb, 		/* in, points to command to perform */
	unsigned char 	*sb, 		/* in, points to sense_buffer memory */
	int 			flags,  	/* bitmask of F_ATA_CMD_MODE_FLAGS: F_ATA_FLAGS_DATA_OUT_CMD or F_ATA_FLAGS_DATA_IN_CMD */
	__u64 			lba64,		/* in/out used only for ATA? */
	char 			*pBuf,		/* in, points to data transfer memory or scatter gather list */
 	unsigned int 	BufSize, 	/* in, byte count of data transfer */
	unsigned int 	*presultSize /* is not used */
	)
{

	XSTATUS status = X_ERROR;
	/* WARNING: in this function, call memcpy(&io_hdr.pack_id,&lba64, sizeof(lba64));
	 * since the size of pack_id is only 32 bits, this causes overflow!
	 * However, this is the way it is used for ATA passthrough commands.
	 * This works only because the next field in the structure, usr_ptr
	 * (size 32 bits), is not used. */
	struct sg_io_hdr io_hdr;
	int res = 0;
	char key = ' ',code = ' ',q = ' '; /* Used to keep the compiler happy*/

	XTVHD_LINUX_DEVICE * pDevice = NULL;
 	XDEBUG_DEFINE_FUNC(XtvhdLinux_SCSI_Command)

	ARGSUSED_PVOID(&key);
	ARGSUSED_PVOID(&code);
	ARGSUSED_PVOID(&q);

	status = XtvhdLinux_GetDevice(deviceId, &pDevice);
	XERR_GO_P(XSTATUS_OK , status);

	if (strncmp(pDevice->DeviceName,"/dev/sd",7)) {  /* check device name start */
		/* /dev/hda. Not SCSI.*/
		XERR_RAISE(status, XSTATUS_ERROR);
	}
	memset(sb, 0, SENSE_BYTES_LEN);
	memset(&io_hdr, 0, sizeof(struct sg_io_hdr));

	io_hdr.dxfer_direction = SG_DXFER_NONE;
	if (flags & F_ATA_FLAGS_DATA_OUT_CMD) {
		io_hdr.dxfer_direction = SG_DXFER_TO_DEV;
	}
	else if (flags & F_ATA_FLAGS_DATA_IN_CMD) {
		io_hdr.dxfer_direction = SG_DXFER_FROM_DEV;
	}
	io_hdr.interface_id	= 'S';
	io_hdr.mx_sb_len = SENSE_BYTES_LEN;
	io_hdr.dxfer_len = BufSize;
	io_hdr.dxferp = pBuf;
	io_hdr.cmdp	= cdb;
	io_hdr.sbp = sb;
	io_hdr.timeout = SGIO_TIMEOUT;
	if ((IS_JM(cdb[0])) ||(cdb[0] == SATL_OPCODE_12)){/* JM or sat12*/
		io_hdr.cmd_len = 12;
	} else if (cdb[0] == SATL_OPCODE_16){
		io_hdr.cmd_len = SCSI_SAT16_LEN; /* default command len */
	}else{
		io_hdr.cmd_len = 6;
	}
	/* WARNING: field pack_id is of type int, size 32 bits.  This line copies 64 bits
	 * into a 32 bit field, causing overflow. However, this is the way it is used for
	 * ATA passthrough commands. It works only because the next field
	 * in the structure, usr_ptr (size 32 bits), is not used. */
	memcpy(&io_hdr.pack_id,&lba64, sizeof(lba64));

	res=ioctl(pDevice->File, SG_IO, &io_hdr);
	XERR_CHECK_RAISE(res >= 0, status, X_ERROR);
	/* check various errors status
	 The command execution status (SCSI status) is returned in io_hdr.driver_status
	 Regular error is indicated by io_hdr.status == SCSI_CHECK_CONDITION
	 In case of SCSI_CHECK_CONDITION the detailed error information reside in Sense buffer (sb).
	 However, SAT is exception, where sense buffer is used to return ATA registers value. In that case,
	 io_hdr.status == SCSI_CHECK_CONDITION, but it does not means an error.
	 */
	XERR_CHECK_RAISE(io_hdr.host_status == 0 ,  status, X_ERROR);
	XERR_CHECK_RAISE(((io_hdr.driver_status & 0xf) == SCSI_DRIVER_SENSE || io_hdr.driver_status == 0),
							 status, X_ERROR);
	XERR_CHECK_RAISE( (io_hdr.status== 0 || io_hdr.status == SCSI_CHECK_CONDITION),
	 				 status, X_ERROR);
	if (io_hdr.status == SCSI_CHECK_CONDITION) {
		if (IS_SAT(cdb[0]) && (sb[0] == 0x72)) {
			/* SAT reports ATA registers in sense  buffer, so make sure that this is the returned format */
			/* Sense Data additional length ==     sb[7]  */
			/* Sense Data Descriptor type ==     sb[8]  ; for SAT it should be 9*/
			/* Sense Data Descriptor length ==     sb[9]  */
			XERR_CHECK_RAISE( sb[7] >= 14 && sb[8] == 9 && sb[9] >= 12, status, X_ERROR);
		}
		else {
			/*  regular SCSI return status  */
			XERR_CHECK_RAISE(io_hdr.status != SCSI_CHECK_CONDITION, status, X_ERROR);
		}
	}

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	if (res==-1) {
		XDEBUG_LOW_REPORT_2(0u," SG_IO ioctl error %d (=%s) \n",
						errno, strerror(errno));
		printHEX(cdb, io_hdr.cmd_len, "print cdb");
	}
	else if (status != XSTATUS_OK) {
		/* bad SCSI status */
		if (io_hdr.status==SCSI_CHECK_CONDITION) {
			if ((sb[0] & 0x7e) == 0x70) {
				key = sb[2] & 0xf;
				code = sb[12];
				q = sb[13];
			}
			else {
				key = sb[1] & 0xf;
				code = sb[2];
				q = sb[3];
			}
			XDEBUG_ERROR_3(0u,"sense: key=0x%x, code=0x%x, qualifier=0x%x", key, code, q);
		}
		if ((key == 0x5) && (code == 0x24)) {
			/* illegal request code meaning not supported, no need to print */
			XDEBUG_LOW_REPORT_1(0u,"SCSI command not supported, code = %x", cdb[0]);

		} else {
			XDEBUG_ERROR_1(0u,"fd=%d",pDevice->File);
			XDEBUG_ERROR_3(0u,"status=0x%x, host_status=0x%x, driver_status=0x%x",
			io_hdr.status, io_hdr.host_status, io_hdr.driver_status);
			printHEX((unsigned char *)(sb), SENSE_BYTES_LEN, "print sb");
			printHEX(cdb, io_hdr.cmd_len, "print cdb");
			printHEX((unsigned char *)(&io_hdr), sizeof(io_hdr),"print io_hdr");
			if ((BufSize != 0) && (BufSize < 256)) {
				printHEX((unsigned char *)pBuf, BufSize, "print payload");
			}
		}
	}
	return status;
}

/* init SCSI cdb for SAT command */
static void XtvhdLinux_ATAregs2SCSI_SAT(XHDDLOW_ATA_CMD *pATACmd, unsigned char *cdb)
{
	int flags;
	XDEBUG_DEFINE_FUNC(XtvhdLinux_ATAregs2SCSI_SAT)

	memset(cdb,0,SCSI_SAT16_LEN);
	cdb[2] = SATL_T_LENGTH_NO_DATA ;
	flags=pATACmd->ata_cmd_mode;
	if (flags & F_ATA_FLAGS_DATA_OUT_CMD) {
		cdb[2] |= SATL_T_DIR_OUT | SATL_BYTE_BLOCK_BLOCKS | SATL_T_LENGTH_SECTOR_COUNT;
		if (flags & F_ATA_FLAGS_DMA_CMD) {
			cdb[1] = (unsigned char)SATL_PROTOCOL_UDMA_OUT;
		}
		else  {
			cdb[1] = (unsigned char)SATL_PROTOCOL_PIO_OUT;
		}
	}
	else if (flags & F_ATA_FLAGS_DATA_IN_CMD) {
		cdb[2] |= SATL_T_DIR_IN | SATL_BYTE_BLOCK_BLOCKS | SATL_T_LENGTH_SECTOR_COUNT;
		if (flags & F_ATA_FLAGS_DMA_CMD) {
			cdb[1] = SATL_PROTOCOL_UDMA_IN;
		}
		else  {
			cdb[1] = SATL_PROTOCOL_PIO_IN;
		}
	}
	else {
		cdb[1] = SATL_PROTOCOL_NO_DATA;
	}
	/* set SAT16 command */
	if (flags & F_ATA_FLAGS_48BIT_CMD) {
		XDEBUG_LOW_REPORT_0(0u," use SAT16");
		cdb[0] = SATL_OPCODE_16;
		cdb[1] |= SATL_EXTEND;

		cdb[3] = pATACmd->pATARegsExt->FeaturesErr;
		cdb[5] = pATACmd->pATARegsExt->SectorCount;
		cdb[7] = pATACmd->pATARegsExt->Sector;
		cdb[9] = pATACmd->pATARegsExt->CylinderLow;
		cdb[11] = pATACmd->pATARegsExt->CylinderHigh;

		cdb[4] = pATACmd->pATARegs->FeaturesErr;
		cdb[6] = pATACmd->pATARegs->SectorCount;
		cdb[8] = pATACmd->pATARegs->Sector;
		cdb[10] = pATACmd->pATARegs->CylinderLow;
		cdb[12] = pATACmd->pATARegs->CylinderHigh;

		cdb[13] = pATACmd->pATARegs->Head;
		cdb[14] = pATACmd->pATARegs->CmdStat;
	/* set SAT12 command */
	}else{
		XDEBUG_LOW_REPORT_0(0u," use SAT12");
		cdb[0] = SATL_OPCODE_12;

		cdb[3] = pATACmd->pATARegs->FeaturesErr;
		cdb[4] = pATACmd->pATARegs->SectorCount;
		cdb[5] = pATACmd->pATARegs->Sector;
		cdb[6] = pATACmd->pATARegs->CylinderLow;
		cdb[7] = pATACmd->pATARegs->CylinderHigh;

		cdb[8] = pATACmd->pATARegs->Head;
		cdb[9] = pATACmd->pATARegs->CmdStat;
	}

}
static void XtvhdLinux_ATAregs2lba64(XHDDLOW_ATA_CMD *pATACmd, __u64 *lba64)
{
	unsigned long lba = 0;

	*lba64 = pATACmd->pATARegs->Head & 0x4; /* bits 24-27  for 28 bit addressing */
	if (pATACmd->ata_cmd_mode & F_ATA_FLAGS_48BIT_CMD) {
		lba = pATACmd->pATARegsExt->CylinderHigh;
		lba = lba<<8;
		lba += pATACmd->pATARegsExt->CylinderLow;
		lba = lba<<8;
		lba += pATACmd->pATARegsExt->Sector;
		*lba64 = (__u64)lba;
	}
	*lba64 = (*lba64)<<24;
	lba = pATACmd->pATARegs->CylinderHigh;
	lba = lba<<8;
	lba += pATACmd->pATARegs->CylinderLow;
	lba = lba<<8;
	lba += pATACmd->pATARegs->Sector;
	*lba64 += (__u64)lba;
}
/* Check if we received ATA registres in teh sense bytes. If yes copy to pATACmd structure */
static void XtvhdLinux_sb2ATAregs(XHDDLOW_ATA_CMD *pATACmd, unsigned char *sb)
{
	XDEBUG_DEFINE_FUNC(XtvhdLinux_sb2ATAregs)

	if (sb[0] != 0x72 ) {
		/* not data descriptor format, return no error status */
		pATACmd->pATARegs->CmdStat = 0;
		pATACmd->pATARegs->FeaturesErr = 0;
		return;
	}
	pATACmd->pATARegs->FeaturesErr = sb[11];
	pATACmd->pATARegs->SectorCount = sb[13];
	pATACmd->pATARegs->Sector = sb[15];
	pATACmd->pATARegs->CylinderLow = sb[17];
	pATACmd->pATARegs->CylinderHigh = sb[19];
	pATACmd->pATARegs->Head = sb[20];
	pATACmd->pATARegs->CmdStat = sb[21];
	if (pATACmd->ata_cmd_mode & F_ATA_FLAGS_48BIT_CMD) {
		pATACmd->pATARegsExt->SectorCount = sb[12];
		pATACmd->pATARegsExt->Sector = sb[14];
		pATACmd->pATARegsExt->CylinderLow = sb[16];
		pATACmd->pATARegsExt->CylinderHigh = sb[18];
	}

}
#ifndef FUSION_MODULE
/*
	Calls the START_STOP SCSI command and prints the manufacter name and the device model.
	Very usefull for debugging. Very small overhead (just transferring the command and the Iquiry data
	Input:
	deviceId	MSD_DEVICE_ID
	start [in] 0 = stop, 1 = start
*/
static XSTATUS XtvhdLinux_SCSI_START_STOP(MSD_DEVICE_ID deviceId, int start)
{
	XSTATUS			status;
	unsigned char 	cmd[START_STOP_CMDLEN] = {0}; 		/* points to command to perform */
	int 			flags=0;  	/* Indicationg if the command is read, write or no data
									It uses  F_ATA_CMD_MODE_FLAGS: F_ATA_FLAGS_DATA_OUT_CMD or F_ATA_FLAGS_DATA_IN_CMD */
	unsigned char sb[SENSE_BYTES_LEN];

	XDEBUG_DEFINE_FUNC(XtvhdLinux_SCSI_START_STOP)

	cmd[0] = START_STOP_CMD;
	if (start) {
		cmd[4] = 1;		   /* start */
	}

	status = XtvhdLinux_SCSI_Command(deviceId, cmd, sb, flags, 0, NULL, 0, 0);
	XERR_GO_P(XSTATUS_OK , status);
	status = XSTATUS_OK;

XDEBUG_EXIT_POINT
	return status;
}

static XSTATUS XtvhdLinux_spindown_HDD(MSD_DEVICE_ID deviceId, XUCHAR opcode)
{
	XSTATUS status = X_ERROR;
	XSTATUS status1 = X_ERROR;
	XI64 lba_null;
	XDEBUG_DEFINE_FUNC(XtvhdLinux_spindown_HDD)

	XI64SetLong(&lba_null, 0, 0);
	XDEBUG_LOW_REPORT_0(0u,"Try ATA");
	status1 = ATA_PIO_RdWr(deviceId, NULL, &lba_null, 0, F_ATA_FLAGS_DATA_NONE, opcode);
	if (status1 != XSTATUS_OK) {
		XDEBUG_LOW_REPORT_0(0u,"Try SCSI Start_Stop");
		status = XtvhdLinux_SCSI_START_STOP(deviceId, 0);  /* stop */
		XERR_GO_P(status, XSTATUS_OK);
	}
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	if (status1 != XSTATUS_OK) {
		XDEBUG_WARNING_1(0u,"ATA_PIO_RdWr failed, error %d", status1);
	}
	if (status != XSTATUS_OK) {
		XDEBUG_ERROR_1(0u,"XtvhdLinux_SCSI_START_STOP failed, error %d", status);
	}
	return status;
}

/* internal flags */
static XSTATUS XtvhdLinux_wakeup_HDD(MSD_DEVICE_ID deviceId)
{
	XSTATUS status = X_ERROR;
	int res = 0;
	XTVHD_LINUX_DEVICE * pDevice;
	XDEBUG_DEFINE_FUNC(XtvhdLinux_wakeup_HDD)

	status = XtvhdLinux_GetDevice(deviceId, &pDevice);
	XERR_GO_P(status, XSTATUS_OK);
	/* /dev/sda:  no reset for these devices standby was used instead just access media to wake up the disk */
	if (strncmp(pDevice->DeviceName,"/dev/sd",7)) {  /* check device name start */
		/* /dev/hda */
		res = ioctl(pDevice->File, HDIO_DRIVE_RESET, NULL);
		XERR_CHECK_RAISE(0 == res, status, X_ERROR);
		X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec() / 10);
	}
	/* now access media to make it active (read sector 10) */
	/* Please note that the cache was released when setting the mode to standby,
			so no issue of reading from cache */
	status = XHddLowRead(deviceId, 10, s_buff, 1);
	/* status is not important, we just want to wake up the disk */

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	if(res == -1){
		XDEBUG_ERROR_2(0u,"HDIO_DRIVE_RESET ioctl error %d (=%s)",
						errno, strerror(errno));
	}
	return status;
}
#endif /* not FUSION_MODULE */

static void printHEX(unsigned char * ptr, int count, char * title)
{
	int i=0;
	XDEBUG_DEFINE_FUNC(printHEX);
	/* this statement is only in order to avoid warning.
		the usual way is to use ARGSUSED_INT, however adding the header file xtvdisk.h to this file
		cauese a lot of error.*/
	i = i;
#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT

	XDEBUG_ERROR_1(0u,"%s", title);
	XDEBUG_ERROR_0(0u,"addr  HEX Values");
	for (i=0; i<count; i+=16)
	{
		XDEBUG_ERROR_9(0u,"%4.4d  %2.2x %2.2x %2.2x %2.2x %2.2x %2.2x %2.2x %2.2x",
			i,*ptr,*(ptr+1),*(ptr+2),*(ptr+3),*(ptr+4),*(ptr+5),*(ptr+6),*(ptr+7));
		ptr += 8;
		XDEBUG_ERROR_8(0u,"     %2.2x %2.2x %2.2x %2.2x %2.2x %2.2x %2.2x %2.2x\n",
			*ptr,*(ptr+1),*(ptr+2),*(ptr+3),*(ptr+4),*(ptr+5),*(ptr+6),*(ptr+7));
		ptr += 8;
	}
#endif
}

static int XtvhdLinux_is48BitCommand(XHDDLOW_ATA_CMD *pATACmd){
	return pATACmd->ata_cmd_mode & F_ATA_FLAGS_48BIT_CMD;
}
static int XtvhdLinux_isSCTCommand(XHDDLOW_ATA_CMD *pATACmd){
	return (pATACmd->pATARegs->CmdStat == ATA_SMART)
		   && (pATACmd->pATARegs->Sector == ATA_SCT_SUB_CMD_PAGE);
}

#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT

/* JM and ATACB are currently for test support only (e.g cunit, xtvfs_utils) */
static XSTATUS XtvhdLinux_ExecATA_ioctl_SGIO_JM(MSD_DEVICE_ID deviceId, XHDDLOW_ATA_CMD *pATACmd,
								char *pBuf,	unsigned int BufSize, unsigned int *presultSize)
{
	XSTATUS status = X_ERROR;

	unsigned char cdb[SCSI_SAT16_LEN];
	unsigned char sb[SENSE_BYTES_LEN];
	__u64 lba64 = 0;
	char regbuf[16];
	int static port = -1;
 	XDEBUG_DEFINE_FUNC(XtvhdLinux_ExecATA_ioctl_SGIO_JM)

	if (XtvhdLinux_is48BitCommand(pATACmd)){
		XDEBUG_ERROR_0(0u,"JM have no support for 48 bit command");
		status = XSTATUS_NOT_AVAILABLE;
		XERR_GO_P(XSTATUS_OK , status);
	}
	/* detect device  port  - performed only once */
	if (port == -1)
	{
		memset(cdb,0,sizeof(cdb));
		cdb[ 0] = JMICRON; cdb[ 1] = 0x10;
		cdb[ 4] = 0x01; /* size */
		cdb[ 6] = 0x72; cdb[ 7] = 0x0f; /* address */
		 cdb[11] = 0xfd;  /* opcode */
		XDEBUG_LOW_REPORT_0(0u,"JM - get report");
		status = XtvhdLinux_SCSI_Command(deviceId, cdb, sb, F_ATA_FLAGS_DATA_IN_CMD,
											   lba64, regbuf, 1, presultSize);
		XERR_GO_P(XSTATUS_OK , status);
		switch (regbuf[0] & 0x44) {
			case 0x04:	port = 0;
						break;
			default:	port = 1;
						break;
		}
	}

	/* JM run the requested command */
	XDEBUG_LOW_REPORT_0(0u," JM - run command");
	XtvhdLinux_ATAregs2lba64(pATACmd, &lba64);
	XtvhdLinux_ATAregs2SCSI_JM(pATACmd, cdb);
	status = XtvhdLinux_SCSI_Command(deviceId, cdb, sb, pATACmd->ata_cmd_mode,
										   lba64, pBuf, BufSize, presultSize);
	XERR_GO_P(XSTATUS_OK , status);

	/* get ATA register of the last commnad */
	XDEBUG_LOW_REPORT_0(0u,"JM - read registers");
	memset(cdb,0,sizeof(cdb));
	cdb[ 0] = JMICRON;	cdb[ 1] = 0x10;
	cdb[ 4] = 16;	/* size */
	cdb[ 6] = (port == 0 ? 0x80 : 0x90);	/* address : 0x80 for master .0x90 for slave*/
	cdb[11] = 0xfd;  /* opcode */
	status = XtvhdLinux_SCSI_Command(deviceId, cdb, sb, F_ATA_FLAGS_DATA_IN_CMD,
										   lba64, regbuf, 16, presultSize);
	XERR_GO_P(XSTATUS_OK , status);

	XtvhdLinux_JM2ATAregs(pATACmd, (unsigned char*)regbuf);
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	return status;
}

static void XtvhdLinux_JM2ATAregs(XHDDLOW_ATA_CMD *pATACmd, unsigned char *buf)
{
	pATACmd->pATARegs->FeaturesErr = buf[13];
	pATACmd->pATARegs->SectorCount = buf[0];
	pATACmd->pATARegs->Sector = buf[6];
	pATACmd->pATARegs->CylinderLow = buf[4];
	pATACmd->pATARegs->CylinderHigh = buf[10];
	pATACmd->pATARegs->Head = buf[9];
	pATACmd->pATARegs->CmdStat = buf[14];
}

/* init SCSI cdb for JM command */
static void XtvhdLinux_ATAregs2SCSI_JM(XHDDLOW_ATA_CMD *pATACmd, unsigned char *cdb)
{
	int flags;
	unsigned long size;

/* this function is not complete	due to missing data about SCSI command used by JM */
/* Never the less this implementation seem enough knowledge to perfrom ATA commands  FEB 2010 */
	memset(cdb,0,SCSI_SAT16_LEN);
	cdb[1] = 0;
	flags=pATACmd->ata_cmd_mode;
	size = pATACmd->pATARegs->SectorCount * 512;
	if (flags & (F_ATA_FLAGS_DATA_OUT_CMD | F_ATA_FLAGS_DATA_IN_CMD)) {
		cdb[4] = (unsigned char)(size & 0xff) ;   /* high order of block count */
		size = (size&0xff00)>>8;
		cdb[3] = (unsigned char)(size & 0xff);   /* high order of block count */
		if (flags & F_ATA_FLAGS_DATA_IN_CMD) {
		cdb[1] = 0x10;
		}
	}
	cdb[0] = JMICRON;
	cdb[5] = pATACmd->pATARegs->FeaturesErr;
	cdb[6] = pATACmd->pATARegs->SectorCount;
	cdb[7] = pATACmd->pATARegs->Sector;
	cdb[8] = pATACmd->pATARegs->CylinderLow;
	cdb[9] = pATACmd->pATARegs->CylinderHigh;
	cdb[10] = pATACmd->pATARegs->Head;
	cdb[11] = pATACmd->pATARegs->CmdStat;
}

/* JM and ATACB are currently for test support only (e.g cunit, xtvfs_utils) */
static XSTATUS XtvhdLinux_ExecATA_ioctl_SGIO_ATACB(MSD_DEVICE_ID deviceId, 	XHDDLOW_ATA_CMD *pATACmd,
	char *pBuf,	unsigned int BufSize, 	unsigned int *presultSize)
{
 	XDEBUG_DEFINE_FUNC(XtvhdLinux_ExecATA_ioctl_SGIO_ATACB)

	XDEBUG_ERROR_0(0u,"ATACB is not supported yet");

	/* TBD add  SCSI support code */
	return XSTATUS_NOT_AVAILABLE;
}

/*
     bad sector can be created with one of the two:
     1.	Write UNC command
     2. 	SCT long access command
     return 1 if the current command is one of two, otherwise 0.
*/
static int XtvhdLinux_isCreateBadSectorCommand(XHDDLOW_ATA_CMD *pATACmd, char *pBuf){

	return ((pATACmd->pATARegs->CmdStat == ATA_WRITE_UNC_EXT) /* UNC command for bad sector */
		||  ((XtvhdLinux_isSCTCommand(pATACmd)) /* SCT command for bad sector: */
		   &&(pATACmd->pATARegs->FeaturesErr == ATA_SCT_WRITE_SUB_CMD)
		   &&(XtvhdLinux_get_ushort((unsigned char *)&pBuf[0]) == 1)/* long access */
		   &&(XtvhdLinux_get_ushort((unsigned char *)&pBuf[2]) == 2))); /* write */
}

static unsigned short XtvhdLinux_get_ushort(unsigned char *address) {
	unsigned short v;
	v = (unsigned short)address[1];
	v <<=8;
	v += (unsigned short)address[0];
	return (v);
}

	/* for testing purpose, send identify command and check sector per track value
		This allows to set partition start at 63 or 64 */
static int get_spt_from_disk(int deviceId)
{
	XSTATUS 			status = X_ERROR;
	int 				res = -1;
	XTVHD_LINUX_DEVICE *pDevice;
	/*
	HDIO_GETGEO
	Returns the BIOS disk parameters in the following structure:
	*/
	struct hd_geometry 	geo;

	XDEBUG_DEFINE_FUNC(get_spt_from_disk)

	status = XtvhdLinux_GetDevice(deviceId, &pDevice);
	XERR_GO_P(status, XSTATUS_OK);

	res = ioctl(pDevice->File, HDIO_GETGEO, &geo);
	XERR_CHECK_RAISE(0 == res, status, X_ERROR);

	res = geo.sectors;

	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	return res;
}
#endif
