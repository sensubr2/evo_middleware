/*****************************************************************************\
Copyright (c) NDS Limited 2005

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
\Implementation details: 

Project:		XTV 
Module:			XTVFS
File:			WindowsPosixImplementation.c
Author:			Elad Dinur
Date:			1/11/2009

Description:	Implementation of the posix layer required by User Space Linux
				implementation of XT-T064. This module is used for testing on
				PC running windows. 
\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "WindowsPosixImplementation.h"
#include "xtvhd_linux.h"
#include "linux_hdreg.h"
#include "linux_sg.h"
#include "xtvfs_test_support.h"
#include "xtvfs_xdebug.h"
#include "xsector.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("WindowsPosixImplementation.c",XFS)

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
#define  ATA_IDENT_SECTOR_ALIGN_OFFSET 209
#define  ATA_IDENT_BLK_SIZE_LOW_OFFSET 117
#define  ATA_IDENT_BLK_SIZE_HIGH_OFFSET 118
#define  ATA_IDENT_FEAT_SUP_3_OFFSET 119
#define  ATA_IDENT_FEAT_SUP_3_UNC 0x4


#define ATA_DRIVER_TIME_OUT 8
#define WPI_MAX_DEVICE_NAME 20 // the maximum device name (example: /dev/hda)
#define WPI_MAX_DEVICES     4  // the maximum number of devices that can be connected  
#define WPI_MAX_OPEN_FILES	10 // the maximum number of open handles on the different devices 
#define WPI_MAX_FILENAME 200   // the maximum possible filename for disk emulation (example:XtvPc.dsk0)
#define WPI_MAX_SPAN_SIZE 4    // the maximum number of real disks that can emulate a device
#define WPI_VALID_FD_ENTRY 1   // a valid handle entry identifier 
#define WPI_INVALID_FD_ENTRY 0 // an invalid handle entry identifier
#define SIM_MAX_BAD_SECTOR	100 //the maximum number of bad sectors possible in simulation

/* @brief holds the possible parameters of an emulated disk */
typedef struct _DISK_DRIVER_PARAMETERS {
	int span_size ; /* number of real disks the emulates the device*/
	int span[WPI_MAX_SPAN_SIZE] ;  /* the numbers of the real disks as described in computer management*/
	char device_real_name[WPI_MAX_FILENAME] ; /* the emulated real name example (C: or XtvPc.dsk0)*/
	XSECTOR disk_allocated_size ; /* the actual allocated size for a file disk */
	XSECTOR disk_emulated_lba_count; /* the emulated size of the device*/

	int SIM_BadSector_Count;	/*the current number of bad sectors existing in simulation mode*/
	XSECTOR last_lba[WPI_MAX_SPAN_SIZE] ;  /* the last lba of each real disk */
	XSECTOR SIM_BadSector[SIM_MAX_BAD_SECTOR]; /*Array containing the LBA of simulated bad sectors*/
	int is_real_drive; /* indicate if real_drive */
	int is_4k ; /* is the device emulates 4k (not relevant for real disk) */
	int is_boot_63; /* is boot sector at address 63 */
	int is_ATA_supported; /* is ATA pass through supported */
	int is_disk_Disconneted; 
} DISK_DRIVER_PARAMETERS ; 

/* the virtual table of disk operation */
typedef struct _DISK_DRIVER_OPERATIONS {
	void (*pOpen)(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters); 
	int (*pClose)(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters);
	XSECTOR (*pGetSize)(int wpi_fd,DISK_DRIVER_PARAMETERS *parameters); 
	int (*pFsync)(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) ;
	off_t (*pSeek)(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, off_t offset) ;
	ssize_t (*pRead) (int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked);
	ssize_t (*pWrite)(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked);
} DISK_DRIVER_OPERATIONS; 

/* a device entry */
typedef struct _DEVICE_ID_ENTRY {
	char device_name[WPI_MAX_DEVICE_NAME];   /* the name of the device (example /dev/hda)*/
	DISK_DRIVER_PARAMETERS device_parameters ;   /* the parameter of the emulation*/
	DISK_DRIVER_OPERATIONS *virtual_table ;       /* the functions virtual table of the emulation */
} DEVICE_ID_ENTRY; 
/* open device entry */
typedef struct _DEVICE_WPI_FD_ENTRY {
	int isValid ;			/* is the entry valid (describes an open device)*/
	int device_index ;		/* an index into the device array which represents the device of to the entry*/
	off_t span_device_offset ; /* the offset of the current position in the device (used only for real disk! for other disks windows handles it)*/
	HANDLE handle[WPI_MAX_SPAN_SIZE] ;  /* the list of handles to actual disks*/
}DEVICE_WPI_FD_ENTRY;

/*****************************************************************************\
\Constants
\*****************************************************************************/
/**
	This constant is checked in the open functions for real disk and partition disk.
	if the value of real_disk_enabled is not zero, 
*/
#ifdef XTVSER_FEATURE_XTVFS_REAL_DISK_ENABLE
static const int								real_disk_enabled = 1 ; 
#else
static const int								real_disk_enabled = 0 ; 
#endif

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
static int findDeviceByName(const char * name);
static int allocateFileDescriptorEntry(void) ;
static XSECTOR getDeviceActualLbaCount(HANDLE fd) ;
static void deallocateFileDescriptorEntry(int wpi_fd) ;
static int generic_disk_close(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) ;
static int generic_fsync(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) ;
static off_t generic_seek(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, off_t offset);
static ssize_t generic_write(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked_in_bytes) ;
static ssize_t generic_read(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked_in_bytes) ;
static XSECTOR real_disk_GetSize(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) ;
static int real_disk_close(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) ;
static off_t real_disk_seek(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, off_t offset);
static ssize_t real_disk_write(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked_in_bytes) ;
static ssize_t real_disk_read(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked_in_bytes) ;
static void real_disk_open(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) ;
static XSECTOR file_disk_GetSize(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) ;
static void file_disk_open(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters);
static void partition_disk_open(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters);
static XSECTOR partition_disk_GetSize(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) ;
static void get_device_and_number_of_safe_bytes_and_seek_to_position(int wpi_fd, int span_size , ssize_t bytes_to_address ,ssize_t * safe_bytes, int *device_number) ; 
static int ioctl_SGIO(int wpi_fd, void * arg);
static int ioctl_TASKFILE(int wpi_fd, void * arg);
static void PrintErrorMessage();
static int emulate_ATA(ATA_PASS_THROUGH_EX *pAPTin, ATA_PASS_THROUGH_EX *pAPTout, int device_index, unsigned long  *BytesReturned);
static unsigned char lnx_flags2win(ide_task_request_t *reqtask);
static void PrintErrorOnTrue(int expression, char* str);

/*Bad Sector Functions*/
static int XTVFS_SIM_InsertBadSector(int device_index, XSECTOR lba);
static void XTVFS_SIM_Reset(int device_index);
static int  XTVFS_SIM_ContainsBadSector(int device_index, off_t offset, int length);
static int  XTVFS_SIM_RemoveBadSector(int device_index, off_t offset, int length);

/*simulate disconnect disk during running*/
static int  XTVFS_SIM_disconnectDisk(int device_index);
static int  XTVFS_SIM_connectDisk(int device_index);
static int  XTVFS_SIM_IsDiskDisconnected(int device_index);

/*sparse file support */
HANDLE SparseCreateFile(LPCTSTR fileName, unsigned long dwDesiredAccess, unsigned long dwShareMode);
int SparseFileSupported(LPCTSTR path);
unsigned long SparseSetZero(HANDLE fd, off_t start, off_t size);


/*****************************************************************************\
\Variables
\*****************************************************************************/
static DISK_DRIVER_OPERATIONS real_disk_operations = {
	real_disk_open,
	real_disk_close,
	real_disk_GetSize,
	generic_fsync,
	real_disk_seek,
	real_disk_read,
	real_disk_write
};

static DISK_DRIVER_OPERATIONS file_disk_operations = {
	file_disk_open,
	generic_disk_close,
	file_disk_GetSize,
	generic_fsync,
	generic_seek,
	generic_read,
	generic_write
};

static DISK_DRIVER_OPERATIONS partition_disk_operations = {
	partition_disk_open,
	generic_disk_close,
	partition_disk_GetSize,
	generic_fsync,
	generic_seek,
	generic_read,
	generic_write
};
                                      /* span size */ /*span array */ /* filename */ /* size allocated(in MegaBytes) */ /* emulated disk size (in sectors)*/
#define DEFAULT_INTERNAL_DISK_PARAMETERS {	0,            {0,0,0,0}, "XtvfsPc.dsk0",      9000,	             335544320, 0 } 
#define DEFAULT_EXTERNAL_DISK_PARAMETERS(filename) {0, {0,0,0,0},		filename,			200,			335544320, 0 }

/* 
	definition of device names the will be used in configuration file
	Windows uses the /hdx flavour of disk name ,
	The last two device names are for partition based operation.
 */
static DEVICE_ID_ENTRY s_wpi_devices[WPI_MAX_DEVICES] = 
{ {"/dev/hda", DEFAULT_INTERNAL_DISK_PARAMETERS ,&file_disk_operations},
  {"/dev/hdb", DEFAULT_EXTERNAL_DISK_PARAMETERS("XtvfsPc.dsk1") ,&file_disk_operations},
  {"/dev/hda1", DEFAULT_EXTERNAL_DISK_PARAMETERS("XtvfsPc.dsk2") ,&file_disk_operations},	
  {"/dev/hdb1", DEFAULT_EXTERNAL_DISK_PARAMETERS("XtvfsPc.dsk3") ,&file_disk_operations}
}; 
static DEVICE_WPI_FD_ENTRY s_wpi_file_descriptors_entries[WPI_MAX_OPEN_FILES] = {0} ;


/*==============================================================================================
		PUBLIC FUNCTIONS 
===============================================================================================*/

int open(const char *path, int oflag, int mode) 
{
	int device_index ; 
	int wpi_fd ; 
	/* find device number with device name as given in the path */
	device_index = findDeviceByName(path) ;
	/* allocate a file descriptor */
	wpi_fd = allocateFileDescriptorEntry(); 
	/* open the device according to the number that was found */
	s_wpi_devices[device_index].virtual_table->pOpen(wpi_fd, &s_wpi_devices[device_index].device_parameters); 
	s_wpi_file_descriptors_entries[wpi_fd].device_index = device_index ; 
	return wpi_fd; 
}
int ioctl(int wpi_fd, int request, void * arg)
{
	XSECTOR *p_device_size64; 
	unsigned long *p_device_size; 
	int * p_sector_size ; 
	struct hd_geometry *p_geo;
	int result = 0;
	int device_index = s_wpi_file_descriptors_entries[wpi_fd].device_index ; 
	int is_boot_63 = s_wpi_devices[device_index].device_parameters.is_boot_63;
	int is_ATA_supported = s_wpi_devices[device_index].device_parameters.is_ATA_supported;
	XDEBUG_DEFINE_FUNC(ioctl)

	switch(request) {
		case BLKGETSIZE:
			/* for < 2 TB devices */
			p_device_size = (unsigned long*) arg ;
			*p_device_size = (unsigned long)s_wpi_devices[device_index].virtual_table->pGetSize(wpi_fd,&s_wpi_devices[device_index].device_parameters); 
			break ; 
		case BLKGETSIZE64:
			p_device_size64 = (XSECTOR*) arg ;
			//TEMPORARY need to change to XSECTOR
			*p_device_size64 = s_wpi_devices[device_index].virtual_table->pGetSize(wpi_fd,&s_wpi_devices[device_index].device_parameters); 
			/* Need to return size in bytes size in bytes */
			*p_device_size64 = (*p_device_size64)<<9;
			break ; 
		case BLKSSZGET:
			p_sector_size = (int*) arg;
			*p_sector_size = 512 ; 
			break ; 
		case HDIO_DRIVE_TASKFILE:
			/* full ATA pass-through */
			/* 
			Howto cactch bad scetor creation:
			a. Look for Send SCT write long command:
				1. Check ATA command = SMART = 0xb0, FeaturesErr=0xD6,Sector=0xE0, SectorCount=1
				2. Lba is in data bytes: 4-8  4=LSB 8=MSB
				3. Check ATA command = SMART = 0xb0, FeaturesErr=0xD6,Sector=0xE1 SectorCount=2
				This is the making of bad sector
			*/
			result = ioctl_TASKFILE(wpi_fd, arg);
			break ; 
		case SG_IO:
			result = ioctl_SGIO(wpi_fd, arg);
			break ; 
		/* used for POWER state commands, not important for Windows */
		/* this is done as POWER state commands are not supported yet*/
		case HDIO_DRIVE_CMD:
		case BLKFLSBUF:
			result = 0;
			break ; 
		case HDIO_DRIVE_RESET:
			result = XTVFS_SIM_connectDisk(device_index);
			break ;
		case HDIO_GETGEO:
			p_geo = (struct hd_geometry *)arg;
			/* set sector per tracks that will be used for partition start 
			   If ATA pass through is not supported the value should be 63, as in legacy */
			p_geo->sectors = 64;
			if (is_boot_63 || !is_ATA_supported ) {
				p_geo->sectors = 63;
			}
			break ; 
		default:
			XDEBUG_ASSERT_ZERO("Illegal IOCTL request");
	}
	return result; 
}
int close(int wpi_fd)
{
	int retval ; 
	int device_index = s_wpi_file_descriptors_entries[wpi_fd].device_index ; 
	retval = s_wpi_devices[device_index].virtual_table->pClose(wpi_fd,&s_wpi_devices[device_index].device_parameters); 
	deallocateFileDescriptorEntry(wpi_fd);
	return retval ; 
}

int fsync(int wpi_fd)
{
	int device_index = s_wpi_file_descriptors_entries[wpi_fd].device_index ; 
	return s_wpi_devices[device_index].virtual_table->pFsync(wpi_fd,&s_wpi_devices[device_index].device_parameters);
}

off_t lseek64(int wpi_fd, off_t offset, int flag)
{
	int device_index;
	XDEBUG_DEFINE_FUNC(lseek64); 
	XDEBUG_ASSERT(SEEK_SET == flag); 
	/* convert fd to device number*/
	device_index = s_wpi_file_descriptors_entries[wpi_fd].device_index ; 
	return s_wpi_devices[device_index].virtual_table->pSeek(wpi_fd,&s_wpi_devices[device_index].device_parameters,offset);
}

ssize_t read(int wpi_fd, void * buffer, ssize_t size_asked)
{
	ssize_t num_read = -1;
	int device_index = s_wpi_file_descriptors_entries[wpi_fd].device_index ; 
	off_t offset = s_wpi_file_descriptors_entries[wpi_fd].span_device_offset;
	if ( (!XTVFS_SIM_ContainsBadSector(device_index, offset, size_asked)) && (!XTVFS_SIM_IsDiskDisconnected(device_index)))
	{
		num_read = s_wpi_devices[device_index].virtual_table->pRead(wpi_fd,&s_wpi_devices[device_index].device_parameters,buffer, size_asked);
	}
	return num_read;		
}

ssize_t write(int wpi_fd, void * buffer, ssize_t size_asked)
{
	ssize_t num_writen = -1;
	int device_index = s_wpi_file_descriptors_entries[wpi_fd].device_index ; 
	off_t offset = s_wpi_file_descriptors_entries[wpi_fd].span_device_offset;
	XTVFS_SIM_RemoveBadSector(device_index, offset, size_asked);
	if ( !XTVFS_SIM_IsDiskDisconnected(device_index)){
		 num_writen = s_wpi_devices[device_index].virtual_table->pWrite(wpi_fd,&s_wpi_devices[device_index].device_parameters,buffer, size_asked);
	}
	return num_writen;
}

int system(const char *command){

/* do nothing */
	return 0;
}

XTVFSSTATUS XTVFS_SetEmulationRealDisk(char * disk_name, int * span, int span_size, XSECTOR disk_size_in_sectors) 
{
	int idx ; 
	int device_index ; 
	XDEBUG_DEFINE_FUNC(XTVFS_SetEmulationRealDisk);
	XDEBUG_LOW_REPORT_4(0u, "Enter: disk_name=%s, span=%p, span_size=%d, disk_size_in_sectors="XSECTOR_FORMAT_STRING" ", disk_name, span,span_size,disk_size_in_sectors); 
	XDEBUG_ASSERT(span_size <= WPI_MAX_SPAN_SIZE); 
	XDEBUG_ASSERT(span_size > 0); 

	device_index = findDeviceByName(disk_name); 

	s_wpi_devices[device_index].device_parameters.span_size = span_size; 
	s_wpi_devices[device_index].device_parameters.is_real_drive = TRUE;
	for (idx=0; idx < span_size; ++idx) {
		s_wpi_devices[device_index].device_parameters.span[idx] = span[idx];
	}
	s_wpi_devices[device_index].device_parameters.disk_emulated_lba_count = disk_size_in_sectors ; 
	s_wpi_devices[device_index].virtual_table = &real_disk_operations ;

	XDEBUG_LOW_REPORT_0(0u, "Exit:"); 
	return XTVFS_SUCCEED; 
}


XTVFSSTATUS XTVFS_SetEmulationFileDisk( char * disk_name, char * file_name, XSECTOR disk_size_in_sectors,  
					XSECTOR disk_allocated_size, int is_4k, int is_boot_63, int is_ATA)
{
	int device_index ; 
	XDEBUG_DEFINE_FUNC(XTVFS_SetEmulationFileDisk);
	XDEBUG_LOW_REPORT_4(0u, "Enter: disk_name=%s, file_name=%s, disk_size_in_sectors="XSECTOR_FORMAT_STRING", disk_allocated_size=%lu", disk_name,file_name,disk_size_in_sectors,disk_allocated_size); 
	device_index = findDeviceByName(disk_name); 
	XDEBUG_ASSERT(strlen(file_name) < WPI_MAX_FILENAME); 
	strcpy (s_wpi_devices[device_index].device_parameters.device_real_name,file_name);
	s_wpi_devices[device_index].device_parameters.disk_emulated_lba_count = disk_size_in_sectors ;
	s_wpi_devices[device_index].device_parameters.is_4k = is_4k;
	s_wpi_devices[device_index].device_parameters.is_real_drive = FALSE;
	s_wpi_devices[device_index].device_parameters.disk_allocated_size = disk_allocated_size; 
	s_wpi_devices[device_index].virtual_table = &file_disk_operations ;
	s_wpi_devices[device_index].device_parameters.is_boot_63 = is_boot_63;
	s_wpi_devices[device_index].device_parameters.is_ATA_supported = is_ATA;

	XDEBUG_LOW_REPORT_0(0u, "Exit:"); 
	return XTVFS_SUCCEED; 
}

int XTVFS_IsRealDisk(char * disk_name)
{
	int device_index ; 
	XDEBUG_DEFINE_FUNC(XTVFS_IsRealDisk);
	XDEBUG_LOW_REPORT_1(0u, "Enter: disk_name=%s", disk_name); 
	device_index = findDeviceByName(disk_name); 
	return s_wpi_devices[device_index].device_parameters.is_real_drive;

}


XTVFSSTATUS XTVFS_SetEmulationPartitionDisk( char * disk_name, char * partition_name, int is_4k) 
{
	int device_index ; 
	XDEBUG_DEFINE_FUNC(XTVFS_SetEmulationPartitionDisk);
	XDEBUG_LOW_REPORT_2(0u, "Enter: disk_name=%s, partition_name=%s", disk_name,partition_name); 
	device_index = findDeviceByName(disk_name); 
	XDEBUG_ASSERT(strlen(partition_name) < WPI_MAX_FILENAME); 
	strcpy (s_wpi_devices[device_index].device_parameters.device_real_name,partition_name);
	s_wpi_devices[device_index].device_parameters.is_4k = is_4k;
	s_wpi_devices[device_index].device_parameters.is_real_drive = FALSE;

	s_wpi_devices[device_index].virtual_table = &partition_disk_operations ;

	XDEBUG_LOW_REPORT_0(0u, "Exit:"); 
	return XTVFS_SUCCEED; 

}

XTVFSSTATUS XTVFS_SetEmulationFile_is_ATA_supported( char * disk_name, int is_ATA)
{
	int device_index ; 
	XDEBUG_DEFINE_FUNC(XTVFS_SetEmulationFile_is_ATA_supported);
	XDEBUG_LOW_REPORT_2(0u, "Enter: disk_name=%s, is_ATA=%d", disk_name,is_ATA); 
	device_index = findDeviceByName(disk_name); 
	s_wpi_devices[device_index].device_parameters.is_ATA_supported = is_ATA;

	XDEBUG_LOW_REPORT_0(0u, "Exit:"); 
	return XTVFS_SUCCEED; 
}

/*==============================================================================================
						PRIVATE FUNCTIONS 
===============================================================================================*/

static int findDeviceByName(const char * name)
{
	int i = 0 ; 
	XDEBUG_DEFINE_FUNC(findDeviceByName); 
	while (i < WPI_MAX_DEVICES) {
		if (0 == strcmp(name,s_wpi_devices[i].device_name)) {
			break ; 
		} 
		++i; 
	}
	XDEBUG_ASSERT(i < WPI_MAX_DEVICES) ;
	return i ; 
}
static int allocateFileDescriptorEntry(void) 
{
	int i =0 ; 
	XDEBUG_DEFINE_FUNC(allocateFileDescriptorEntry); 
	while (i < WPI_MAX_OPEN_FILES) {
		if (WPI_INVALID_FD_ENTRY == s_wpi_file_descriptors_entries[i].isValid) {
			break ; 
		} 
		++i; 
	}
	XDEBUG_ASSERT(i < WPI_MAX_OPEN_FILES) ;
	s_wpi_file_descriptors_entries[i].isValid = WPI_VALID_FD_ENTRY ; 
	return i ; 
}
static XSECTOR getDeviceActualLbaCount(HANDLE fd) 
{
	int ret ; 
	unsigned long			temp;                   
	GET_LENGTH_INFORMATION	disk_info;
	XDEBUG_DEFINE_FUNC(getDeviceActualLbaCount); 
	ret = DeviceIoControl(fd,  // device we are querying
		IOCTL_DISK_GET_LENGTH_INFO,  // operation to perform
		NULL, 0, // no input buffer, so pass zero
		&disk_info, sizeof(disk_info),  // output buffer
		&temp, // discard count of bytes returned
		(LPOVERLAPPED) NULL);  // synchronous I/O
	XDEBUG_ASSERT(0 != ret); 
	return (XSECTOR) (disk_info.Length.QuadPart >> 9) ; 
}

static void deallocateFileDescriptorEntry(int wpi_fd) 
{
	s_wpi_file_descriptors_entries[wpi_fd].isValid = WPI_INVALID_FD_ENTRY;
}
/*==============================================================================================
							 Disk Driver Object Functions
===============================================================================================*/
static int generic_disk_close(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) 
{
	int ret ; 
	XDEBUG_DEFINE_FUNC(generic_disk_close); 
	ret = CloseHandle(s_wpi_file_descriptors_entries[wpi_fd].handle[0]); 	
	XDEBUG_ASSERT(0 != ret); 
	return 0 ; 
}

static int generic_fsync(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) 
{
	return 0 ; 
}

static off_t generic_seek(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, off_t offset)
{
	int ret; 
	LARGE_INTEGER large_offset_to_set; 
	LARGE_INTEGER large_offset_new; 
	XDEBUG_DEFINE_FUNC(generic_seek); 
        large_offset_new.QuadPart = -1;
	large_offset_to_set.QuadPart = offset ; 
	s_wpi_file_descriptors_entries[wpi_fd].span_device_offset = offset; 
	ret = SetFilePointerEx( s_wpi_file_descriptors_entries[wpi_fd].handle[0] ,large_offset_to_set, &large_offset_new, FILE_BEGIN);
	PrintErrorOnTrue(!ret, "generic_seek:  SetFilePointerEx: is failed!!!!!");
	return large_offset_new.QuadPart ; 
}

static ssize_t generic_write(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked_in_bytes) 
{
	int ret ; 
	unsigned long bytes_written = 0; 
	XDEBUG_DEFINE_FUNC(generic_write) ;
	ret = WriteFile(s_wpi_file_descriptors_entries[wpi_fd].handle[0], buffer, (unsigned long) size_asked_in_bytes, &bytes_written, 0 );
        PrintErrorOnTrue(!ret, "generic_write:  WriteFile: is failed!!!!!");
	return (ssize_t) bytes_written; 
}

static ssize_t generic_read(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked_in_bytes) 
{
	int ret ; 
	unsigned long bytes_read = 0; 
	XDEBUG_DEFINE_FUNC(generic_read) ;
	ret = ReadFile(s_wpi_file_descriptors_entries[wpi_fd].handle[0], buffer, (unsigned long) size_asked_in_bytes, &bytes_read, 0 );
        PrintErrorOnTrue(!ret, "generic_read:  ReadFile: is failed!!!!!");
	return (ssize_t) bytes_read; 
}


/*==============================================================================================
				Disk Driver Object Functions - Real Disk
===============================================================================================*/
static XSECTOR real_disk_GetSize(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) 
{
	XSECTOR lba_count ; 
	if (0 == parameters->disk_emulated_lba_count)  {
		lba_count = parameters->last_lba[parameters->span_size-1]+1; 
	} else {
		lba_count = parameters->disk_emulated_lba_count ; 
	}
	return lba_count ; 
}

static int real_disk_close(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) 
{	
	int i ;
	int ret ; 
	XDEBUG_DEFINE_FUNC(real_disk_close); 
	for(i = 0 ; i < parameters->span_size; ++i)	{
		ret = CloseHandle(s_wpi_file_descriptors_entries[wpi_fd].handle[i]); 	
		XDEBUG_ASSERT(0 != ret); 
	}
	return 0 ; 
}

static off_t real_disk_seek(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, off_t offset)
{
	s_wpi_file_descriptors_entries[wpi_fd].span_device_offset = offset; 
	return offset ; 
}


static ssize_t real_disk_write(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked_in_bytes) 
{
	int device_number ; 
	int ret ; 
	char * temp_buffer = (char *)buffer ; 
	ssize_t bytes_left = size_asked_in_bytes; 
	ssize_t bytes_to_write ; 
	ssize_t bytes_written = 0; 
	unsigned long err;
	char* err_string;
	XDEBUG_DEFINE_FUNC(real_disk_write); 

	while (bytes_left > 0 ) {
		/* get the device number and the number of bytes you can write */
		get_device_and_number_of_safe_bytes_and_seek_to_position(wpi_fd, parameters->span_size , bytes_left, &bytes_to_write, &device_number);
		ret = WriteFile(s_wpi_file_descriptors_entries[wpi_fd].handle[device_number], (void*) temp_buffer, (unsigned long) bytes_to_write, &bytes_written, 0 );
		if(0 == ret){
			err = GetLastError();
			FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 0, 
							err, 0, (LPTSTR)&err_string, 0, 0); 
			printf( "\real_disk_write: write error: %d:%s", err, err_string);
			return size_asked_in_bytes - bytes_left;
		}
		bytes_left -= bytes_written ;
		temp_buffer += bytes_written;
		s_wpi_file_descriptors_entries[wpi_fd].span_device_offset += bytes_written ; 
	}
	return size_asked_in_bytes; 
}

static ssize_t real_disk_read(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters, void * buffer, ssize_t size_asked_in_bytes) 
{
	int device_number ; 
	int ret ; 
	char * temp_buffer = (char *)buffer ; 
	ssize_t bytes_left = size_asked_in_bytes; 
	ssize_t bytes_to_read ; 
	ssize_t bytes_read; 
	XDEBUG_DEFINE_FUNC(real_disk_read); 

	while (bytes_left > 0 ) {
		/* get the device number and the number of bytes you can read before the end of the device*/
		get_device_and_number_of_safe_bytes_and_seek_to_position(wpi_fd, parameters->span_size ,bytes_left, &bytes_to_read, &device_number);
		ret = ReadFile(s_wpi_file_descriptors_entries[wpi_fd].handle[device_number], (void*)temp_buffer, (unsigned long) bytes_to_read, &bytes_read, 0 );
                PrintErrorOnTrue(!ret, "\real_disk_read:  ReadFile: is failed!!!!!");
		bytes_left -= bytes_read ;
		temp_buffer += bytes_read; 
		s_wpi_file_descriptors_entries[wpi_fd].span_device_offset += bytes_read ; 
	}
	return size_asked_in_bytes; 
}


static void get_device_and_number_of_safe_bytes_and_seek_to_position(int wpi_fd, int span_size , ssize_t bytes_to_address ,ssize_t * safe_bytes, int *device_number) 
{
	int ret ; 
	int i = 0 ; 
	XSECTOR first_lba = (unsigned long) (s_wpi_file_descriptors_entries[wpi_fd].span_device_offset >> 9 ); 
	XSECTOR reference_lba ;
	LARGE_INTEGER big_safe_bytes ;
	LARGE_INTEGER big_size_to_address ; 
	LARGE_INTEGER offset_to_set ; 
	LARGE_INTEGER large_offset_new;
	XSECTOR *device_last_lba = s_wpi_devices[s_wpi_file_descriptors_entries[wpi_fd].device_index].device_parameters.last_lba;

	XDEBUG_DEFINE_FUNC(get_device_and_number_of_safe_bytes_and_seek_to_position); 
	XDEBUG_ASSERT(s_wpi_file_descriptors_entries[wpi_fd].span_device_offset % 512 == 0 ); 
	while ((i < span_size) &&  (first_lba > device_last_lba[i])) {
		++i ; 
	}
	XDEBUG_ASSERT(i < span_size);
	*device_number=i; 
        *safe_bytes = 0;
	reference_lba = ( 0 == i )? 0:device_last_lba[i-1]+1 ; 
	offset_to_set.QuadPart = ((off_t)(first_lba-reference_lba)*512) ; 
	ret = SetFilePointerEx(s_wpi_file_descriptors_entries[wpi_fd].handle[i], offset_to_set, &large_offset_new, FILE_BEGIN);
	XERR_GO(0 != ret); 
	/*The following calculation is to check if there is enough space in the current device to complete the request.
	   However, the calculation has to be done in 64bit variables, because the bytes count may be too big for an unsigned long. 
	*/
	big_size_to_address.QuadPart = bytes_to_address; 
	big_safe_bytes.QuadPart = ((off_t)(device_last_lba[i]-first_lba+1))*512;
	if (big_safe_bytes.QuadPart >= big_size_to_address.QuadPart) {
		*safe_bytes = bytes_to_address ;
	} else {
		XDEBUG_ASSERT(0 == big_safe_bytes.HighPart); 
		*safe_bytes = big_safe_bytes.LowPart ; 
	}
 XDEBUG_EXIT_POINT ;
}

static void real_disk_open(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) 
{
	HANDLE fd ; 
	int retval = -1; 
	int disk_number_index ; 
	char			drive_name[128];
	XSECTOR	temp_last_lba ; 
	XDEBUG_DEFINE_FUNC(real_disk_open); 

	XERR_GO(1 == real_disk_enabled) ; 

	for (disk_number_index = 0 ; disk_number_index <parameters->span_size; ++disk_number_index) {
		XERR_GO(0 != parameters->span[disk_number_index]); 
		sprintf(drive_name,"\\\\.\\PhysicalDrive%d", parameters->span[disk_number_index]);
		
		fd = CreateFile(drive_name, // drive to open
			GENERIC_READ | GENERIC_WRITE,
			FILE_SHARE_READ | FILE_SHARE_WRITE,  // share mode
			NULL,    // default security attributes
			OPEN_EXISTING,  // disposition
			0,       // file attributes
			NULL);   // don't copy any file's attributes
		XERR_GO(INVALID_HANDLE_VALUE != fd); 
		s_wpi_file_descriptors_entries[wpi_fd].handle[disk_number_index] = fd ; 
		/* calculate the last lba of each real disk and set the device parameters accordingly 
		   This is done for each time that the real disk is opened. There is no race condition 
		   as the same value is set in the array each time - this is why we use a temporary variable, on 
		   which all of the calculations are being done.
		*/
		temp_last_lba = getDeviceActualLbaCount(fd) - 1; 
		if (disk_number_index > 0) {
			temp_last_lba += parameters->last_lba[disk_number_index-1] + 1;
		}
		parameters->last_lba[disk_number_index] = temp_last_lba ;
	}
	
	s_wpi_file_descriptors_entries[wpi_fd].span_device_offset = 0 ; 
	retval = 0; 
XDEBUG_EXIT_POINT
	; 
}

/*==============================================================================================
			Disk Driver Object Functions - File Disk
===============================================================================================*/
static XSECTOR file_disk_GetSize(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) 
{
	XSECTOR lba_count ; 
	if (0 == parameters->disk_emulated_lba_count)  {
		lba_count = getDeviceActualLbaCount(s_wpi_file_descriptors_entries[wpi_fd].handle[0]); 
	} else {
		lba_count = parameters->disk_emulated_lba_count ; 
	}
	return lba_count ; 
}


static void file_disk_open(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters)
{	
	HANDLE fd ; 
	int isSparse ;
	BOOL success;
	unsigned long seek_ret;/* , res; */
	LARGE_INTEGER alloc, size;	
	int set_end_ret;
	XDEBUG_DEFINE_FUNC(file_disk_open); 

	/* open the file and allocate handle */
	isSparse = SparseFileSupported(parameters->device_real_name);
	if (isSparse) {
		printf("Using sparse files for emulation\n");
		fd = SparseCreateFile(parameters->device_real_name, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE);
	}
	else {
		XDEBUG_ASSERT(parameters->disk_emulated_lba_count < ULONG_MAX);  /* if emulated size > 2 TB need to use sparse files */
		fd = CreateFile(parameters->device_real_name, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
	}
	XDEBUG_ASSERT(INVALID_HANDLE_VALUE != fd); 
	s_wpi_file_descriptors_entries[wpi_fd].handle[0] = fd ; 
	/* set the size of the file if requested */
	if ( 0 != parameters->disk_allocated_size)	{
		if (isSparse) {
			/* Set full size for the sparse file size */
			alloc.QuadPart = parameters->disk_emulated_lba_count  ; 
			alloc.QuadPart = alloc.QuadPart << 9 ; 
		}
		else {
			/* Set partital size for the regular file size */
			alloc.QuadPart = parameters->disk_allocated_size ; 
			alloc.QuadPart = alloc.QuadPart*1024*1024 ; /* size is MB */
		}
		success = GetFileSizeEx(fd, &size);
		if(size.QuadPart < alloc.QuadPart){	/* Shutdown/Init shouldn't change the disk */
			seek_ret = SetFilePointerEx(fd,alloc, NULL, FILE_BEGIN); 
			XDEBUG_ASSERT(INVALID_SET_FILE_POINTER != seek_ret) ;
			set_end_ret = SetEndOfFile(fd) ; 
			XDEBUG_ASSERT( 0 != set_end_ret) ;
			seek_ret = SetFilePointer(fd, 0 ,NULL, FILE_BEGIN); 
			XDEBUG_ASSERT(INVALID_SET_FILE_POINTER != seek_ret) ; 
		}
	/*
		if (isSparse) {
         Setting zero does not really work. TBD
			res = SparseSetZero(fd, 0, alloc.QuadPart);
			XDEBUG_ASSERT(0 == res) ; 
		}
	*/
	}
}




/*==============================================================================================
			Disk Driver Object Functions - Partition Disk
===============================================================================================*/

static void partition_disk_open(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters)
{
	HANDLE fd ; 
	int retval = -1; 
	char drive_name[128]; 
	XDEBUG_DEFINE_FUNC(partition_disk_open); 
	XERR_GO( 0 != strcmp("C:",parameters->device_real_name)) ; 
	XERR_GO( 1 == real_disk_enabled) ; 
	sprintf(drive_name,"\\\\.\\%s", parameters->device_real_name);

	/* open the file and allocate handle */
	fd = CreateFile(drive_name, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);	
	XDEBUG_ASSERT(INVALID_HANDLE_VALUE != fd); 
	s_wpi_file_descriptors_entries[wpi_fd].handle[0] = fd ; 

	retval = 0; 
XDEBUG_EXIT_POINT
	XDEBUG_ASSERT(0 == retval); 
}

static XSECTOR partition_disk_GetSize(int wpi_fd, DISK_DRIVER_PARAMETERS *parameters) 
{
	return getDeviceActualLbaCount(s_wpi_file_descriptors_entries[wpi_fd].handle[0]);
}


/*-------------------------------------------------*/
static int ioctl_TASKFILE(int wpi_fd, void * arg)
{
	XDEBUG_DEFINE_FUNC(ioctl_TASKFILE)
	int result = -1 ; 
    ide_task_request_t *reqtask;
	ATA_PASS_THROUGH_EX *pAPTin, *pAPTout;
	unsigned long BufSize, ReturnedSize;
	unsigned long Size, size_in, size_out, BytesReturned;
	char *ptmp;
	char *pbuf;
	BOOL retval, ATA_stat=0;
	int device_number = 0; 
	unsigned long *p_ul;
	int device_index = s_wpi_file_descriptors_entries[wpi_fd].device_index;

	/* IMPORTANT NOTE::
		For Linux&ATA, OUT is write and IN is read
		For Windows, in is write and out is read
		variable names take Windows convention!
	*/
    reqtask = (ide_task_request_t *)arg;
	size_out = size_in = sizeof(ATA_PASS_THROUGH_EX);
	if (reqtask->req_cmd == IDE_DRIVE_TASK_OUT) {
		size_in +=  reqtask->out_size;
		BufSize = reqtask->out_size;
	}
	else 
	if (reqtask->req_cmd == IDE_DRIVE_TASK_IN) {
		size_out +=  reqtask->in_size;
		BufSize = reqtask->in_size;
	}
	Size = sizeof(ide_task_request_t);
	pbuf = (char *)arg + Size;
	/* VirtualAlloc of in and  out structures */
	pAPTin = (ATA_PASS_THROUGH_EX *)VirtualAlloc(NULL, size_in, MEM_COMMIT, PAGE_READWRITE);
	XERR_GO(pAPTin != NULL);
	pAPTout = (ATA_PASS_THROUGH_EX *)VirtualAlloc(NULL, size_out, MEM_COMMIT, PAGE_READWRITE);
	XERR_GO(pAPTout != NULL);

	/* set common pqarametrs */
	pAPTin->Length = (unsigned short)size_in;
	pAPTin->TimeOutValue = ATA_DRIVER_TIME_OUT; /* Indicates the number of seconds that are allowed for the request to execute before the OS-specific port driver determines that the request has timed out */
	pAPTin->DataTransferLength = BufSize;   /* Indicates the size, in bytes, of the data buffer. If an underrun occurs, the miniport driver must update this member to the number of bytes that were actually transferred */
	p_ul = (unsigned long *)sizeof(ATA_PASS_THROUGH_EX);
	pAPTin->DataBufferOffset = p_ul;
	/* set data offset for output */
	pAPTout->DataBufferOffset = p_ul;
	pAPTin->AtaFlags = lnx_flags2win(reqtask);
	if (pAPTin->AtaFlags & ATA_FLAGS_DATA_OUT) {
		ptmp = (char *)pAPTin+sizeof(ATA_PASS_THROUGH_EX);
		memcpy(ptmp, pbuf, BufSize);
	}
	else {
		ptmp = (char *)pAPTout+sizeof(ATA_PASS_THROUGH_EX);
	}
	/* ATA-Register */
	pAPTin->CurrentTaskFile[0] = reqtask->io_ports[1];
	pAPTin->CurrentTaskFile[1] = reqtask->io_ports[2];
	pAPTin->CurrentTaskFile[2] = reqtask->io_ports[3];
	pAPTin->CurrentTaskFile[3] = reqtask->io_ports[4];
	pAPTin->CurrentTaskFile[4] = reqtask->io_ports[5];
	pAPTin->CurrentTaskFile[5] = reqtask->io_ports[6];
	pAPTin->CurrentTaskFile[6] = reqtask->io_ports[7];

	pAPTin->Lun = 0;
	pAPTin->PathId = 0;
	pAPTin->TargetId = 0;

	BytesReturned = 0;

	if (pAPTin->AtaFlags & ATA_FLAGS_48BIT_COMMAND) {
	  /* extended address command */
		pAPTin->PreviousTaskFile[0] = reqtask->hob_ports[1];
		pAPTin->PreviousTaskFile[1] = reqtask->hob_ports[2];
		pAPTin->PreviousTaskFile[2] = reqtask->hob_ports[3];
		pAPTin->PreviousTaskFile[3] = reqtask->hob_ports[4];
		pAPTin->PreviousTaskFile[4] = reqtask->hob_ports[5];
	}                          

//		start_time1 =  clock();
	if (s_wpi_devices[device_index].device_parameters.is_real_drive) {
		retval = DeviceIoControl(s_wpi_file_descriptors_entries[wpi_fd].handle[device_number], IOCTL_ATA_PASS_THROUGH, 
									pAPTin, size_in, pAPTout, size_out, &BytesReturned, FALSE);
	}
	else {
		retval = emulate_ATA(pAPTin, pAPTout, device_index, &BytesReturned);
	}
//		stop_time1 =  clock();
//		XDBG_Printf("Elapsed time is %ld mili seconds \n", stop_time1 - start_time1 );
	XERR_GO(retval!=0);
	reqtask->io_ports[1] = pAPTout->CurrentTaskFile[0];
	reqtask->io_ports[2] = pAPTout->CurrentTaskFile[1];
	reqtask->io_ports[3] = pAPTout->CurrentTaskFile[2];
	reqtask->io_ports[4] = pAPTout->CurrentTaskFile[3];
	reqtask->io_ports[5] = pAPTout->CurrentTaskFile[4];
	reqtask->io_ports[6] = pAPTout->CurrentTaskFile[5];
	reqtask->io_ports[7] = pAPTout->CurrentTaskFile[6];

	if (pAPTin->AtaFlags & ATA_FLAGS_48BIT_COMMAND) {
	  /* extended address command */
		reqtask->hob_ports[1] = pAPTout->PreviousTaskFile[0];
		reqtask->hob_ports[2] = pAPTout->PreviousTaskFile[1];
		reqtask->hob_ports[3] = pAPTout->PreviousTaskFile[2];
		reqtask->hob_ports[4] = pAPTout->PreviousTaskFile[3];
		reqtask->hob_ports[5] = pAPTout->PreviousTaskFile[4];
	}                                        

	if (pAPTout->CurrentTaskFile[6] & ATA_ERR_BIT) {
	  /* err bit is set in status */
		ATA_stat = 1;
	}
	else 
	if (pAPTout->CurrentTaskFile[6] & ATA_SE_BIT) {
	  /* stream err bit is set in status */
		ATA_stat = 1;
	}
	else {
		/* OK */
		/* ATA command endded OK. If it was a read, get the data */
		if (BytesReturned > sizeof(ATA_PASS_THROUGH_EX)) {
			/* there is data to get */
			ReturnedSize = BytesReturned - sizeof(ATA_PASS_THROUGH_EX);
			/* check correct alignment of output data */
			XDEBUG_ASSERT(pAPTout->DataBufferOffset >= p_ul); 
			/* at last we can get the data */
			if (ReturnedSize > BufSize)
				ReturnedSize = BufSize;
			ptmp = (char *)pAPTout + sizeof(ATA_PASS_THROUGH_EX);
			memcpy(pbuf, ptmp, ReturnedSize);
		}
	}
	

	result = 0;
XDEBUG_EXIT_POINT
	if (retval==0) {
		printf("ioctl_TASKFILE; IOCTL_ATA_PASS_THROUGH failed\n");
		PrintErrorMessage();

	}
	return result;
}

/*-------------------------------------------------*/
static unsigned char lnx_flags2win(ide_task_request_t *reqtask)
{
	unsigned char tmp = 0;

	if (reqtask->data_phase & TASKFILE_IN_DMA || reqtask->data_phase & TASKFILE_OUT_DMA) 
		tmp = ATA_FLAGS_USE_DMA;
		
	if (reqtask->req_cmd == IDE_DRIVE_TASK_OUT) {
		tmp |= ATA_FLAGS_DATA_OUT;
	}
	else 
	if (reqtask->req_cmd == IDE_DRIVE_TASK_IN) {
		tmp |= ATA_FLAGS_DATA_IN;
	}
	if (reqtask->data_phase & TASKFILE_48) {
		tmp |= ATA_FLAGS_48BIT_COMMAND;
	}
	return tmp;
}

#define SENSE_SIZE 32
/*-------------------------------------------------*/
static int ioctl_SGIO(int wpi_fd, void * arg)
{
	XDEBUG_DEFINE_FUNC(ioctl_SGIO)
	SCSI_PASS_THROUGH *spt;
	char* data;
	unsigned long i, dwBytesReturned, size, size_in, size_out, data_start;
	int res = 0;
	char *cdb;
	char* buf;
	unsigned long *p_ul;
	int buf_size;
	struct sg_io_hdr *p_io_hdr;
	int device_number = 0; 
	int device_index = s_wpi_file_descriptors_entries[wpi_fd].device_index;
	
	dwBytesReturned = 0;
	p_io_hdr = (struct sg_io_hdr *)arg;
	buf = p_io_hdr->dxferp;
	cdb = p_io_hdr->cmdp;
	buf_size = p_io_hdr->dxfer_len;

	data_start = sizeof(SCSI_PASS_THROUGH) + p_io_hdr->mx_sb_len;
	size = buf_size + data_start;
	
	data = VirtualAlloc(NULL, size, MEM_COMMIT, PAGE_READWRITE);
	if (data == NULL) {
		printf("ioctl_SGIO; VirtualAlloc failed\n");
		PrintErrorMessage();
		return -1;
	}

	spt = (SCSI_PASS_THROUGH *)data;
	memset(spt,0, sizeof(SCSI_PASS_THROUGH));
	spt->SenseInfoOffset = sizeof(SCSI_PASS_THROUGH);
	spt->SenseInfoLength = p_io_hdr->mx_sb_len;
	p_ul = (unsigned long *)data_start;
	spt->DataBufferOffset = p_ul;
	spt->Length = sizeof(SCSI_PASS_THROUGH);
	size_in = sizeof(SCSI_PASS_THROUGH);
	size_out = data_start;
	spt->DataIn = SCSI_IOCTL_DATA_UNSPECIFIED;
	if (p_io_hdr->dxfer_direction == SG_DXFER_TO_DEV) {
		spt->DataIn = SCSI_IOCTL_DATA_OUT;
		size_in = data_start + buf_size;
		memcpy(data+data_start,buf,buf_size);
	}
	else 
	if (p_io_hdr->dxfer_direction == SG_DXFER_FROM_DEV) {
		spt->DataIn = SCSI_IOCTL_DATA_IN;
		size_out += buf_size;
	}

	spt->PathId = 0;
	spt->TargetId = 1;
	spt->Lun = 0;
	spt->CdbLength = p_io_hdr->cmd_len; 
	spt->SenseInfoLength = SENSE_SIZE;
	spt->DataTransferLength = 	buf_size;

	spt->TimeOutValue = 30; // TIME_OUT

	for (i=0; i<p_io_hdr->cmd_len; i++)	{
		spt->Cdb[i] = cdb[i];
	}
	res = 0;

	/* SGIO will be used only for real drives conncetted via USB */
	XDEBUG_ASSERT(s_wpi_devices[device_index].device_parameters.is_real_drive);

	if (DeviceIoControl(s_wpi_file_descriptors_entries[wpi_fd].handle[device_number], IOCTL_SCSI_PASS_THROUGH , spt,
					size_in, spt, size_out, &dwBytesReturned, NULL)) 
	{
		char senseK, senseC, senseQ;
		p_io_hdr->status = spt->ScsiStatus;
		p_io_hdr->driver_status = 0;
		p_io_hdr->host_status = 0;
//		printf("SendSCSICmd: IOCTL_SCSI_PASS_THROUGH succeed\n");
		senseK = data[sizeof(SCSI_PASS_THROUGH)+2]&0xf;
		senseC = data[sizeof(SCSI_PASS_THROUGH)+12];
		senseQ = data[sizeof(SCSI_PASS_THROUGH)+13];
		/* for SAT device, return check condition is normal */
		/* if check condition (ScsiStatus != 0x02) or ck_cond bit in cdb[2] is set 
		   then ignore sense bytes they contain ATA register information */
		if ((spt->ScsiStatus == 0x02) && ((cdb[2] & 0x20)== 0)) {  /* 0x20 => ck_cond bit */
			printf("ioctl_SGIO: SCSI Status=0x%x, KCQ=0x%x:%x:%x\n",spt->ScsiStatus,
				senseK, senseC,	senseQ);
		}
		else 
		if (spt->DataIn == SCSI_IOCTL_DATA_IN) {
			res = dwBytesReturned-data_start;
			memcpy(buf,data+data_start,res);
		}
		if (spt->ScsiStatus == 0x02) {
			/* might be SAT command, so get sense bytes */
			memcpy(p_io_hdr->sbp,data+spt->SenseInfoOffset,p_io_hdr->mx_sb_len);
		}
	}
	else {
		// Code to output last error message (GetLastError, etc.)
		printf("ioctl_SGIO; IOCTL_SCSI_PASS_THROUGH failed\n");
		PrintErrorMessage();
		res = -1;
		p_io_hdr->driver_status = SCSI_DRIVER_HARD;
	}
    VirtualFree(data, size, MEM_RELEASE);
	return res;
}
/*-------------------------------------------------*/
static void PrintErrorMessage()
{
	LPVOID lpMsgBuf;
	unsigned long  error = GetLastError();
	FormatMessage( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
		NULL, error, 0, (LPTSTR) &lpMsgBuf,	0, NULL );
	XDBG_Printf("\n error %d %s", error, lpMsgBuf); 
	LocalFree( lpMsgBuf );
}

// TBD - sense bytes

/*-------------------------------------------------*/
/* Convert a portable 16 bit to a  16 bit intel item */
static void fr_WORD ( unsigned char *to,  unsigned long from)                                            /*__fn__*/
{
	*(to + 0)   =   (byte) (from & 0x00ff);
	*(to + 1)   =   (byte) ((from >> 8) & 0x00ff);
}

static int emulate_bad_sector(XSECTOR lba, int device_index)
{
	return XTVFS_SIM_InsertBadSector(device_index, lba);
}

/* get lba from ATA registers. Can be 48 bits. Need to use 64 bits, no matter what XSECTOR size is */
static void get_lba(ATA_PASS_THROUGH_EX *pAPTin, u64 *plba, unsigned long *pnum_sectors)
{
	unsigned long low;
	unsigned long high;
	if (pAPTin->AtaFlags & ATA_FLAGS_48BIT_COMMAND) {
		low = 0;
		high = pAPTin->PreviousTaskFile[4];
		high <<= 8;
		high += pAPTin->PreviousTaskFile[3];
		high <<= 8;
		high += pAPTin->PreviousTaskFile[2];
	}
	else {
		high = 0;
		low = pAPTin->PreviousTaskFile[5] & 0xf;
		low <<= 8;
	}
	low += pAPTin->CurrentTaskFile[4];
	low <<= 8;
	low += pAPTin->CurrentTaskFile[3];
	low <<= 8;
	low += pAPTin->CurrentTaskFile[2];
	
	*plba = high;
	*plba = ((*plba)<<24);
	*plba += low;

	/* get the sector count if the pointer is valid */
	if (pnum_sectors) {
		*pnum_sectors = 0;
		if (pAPTin->AtaFlags & ATA_FLAGS_48BIT_COMMAND) {
			*pnum_sectors = pAPTin->PreviousTaskFile[1];
			*pnum_sectors = ((*pnum_sectors)<<8);
		}
		*pnum_sectors += pAPTin->CurrentTaskFile[1];
	}
	
	return;
}

static int emulate_WRITE_UNC_EXT(ATA_PASS_THROUGH_EX *pAPTin, ATA_PASS_THROUGH_EX *pAPTout, int device_index)
{
	u64 lba = 0;
	
	get_lba(pAPTin, &lba, NULL);

	emulate_bad_sector((XSECTOR)lba, device_index);
	/* set the ATA status */
	pAPTout->CurrentTaskFile[6] = 0x50;

	return 1;
}
	
static int emulate_Read_Verify_EXT(ATA_PASS_THROUGH_EX *pAPTin, ATA_PASS_THROUGH_EX *pAPTout, int device_index)
{
	unsigned long num_sectors;
	u64 xlba;
	off_t offset;
	ssize_t size_asked;
	
	get_lba(pAPTin, &xlba, &num_sectors);
	offset = xlba * 512;
	size_asked = num_sectors * 512;

	/* set the ATA status */
	pAPTout->CurrentTaskFile[6] = 0x50;		/* good status */
	if (XTVFS_SIM_ContainsBadSector(device_index, offset, size_asked)) {
		pAPTout->CurrentTaskFile[6] |= ERR_STAT;		/* add err bit */
		pAPTout->CurrentTaskFile[0] = ECC_ERR;		/* set ecc error bit  */
	}

	return 1;
}

/*-------------------------------------------------*/
static int emulate_Identify(ATA_PASS_THROUGH_EX *pAPTout, int device_index)
{
	unsigned char * ptmp;
	unsigned char * pstart = (unsigned char *)pAPTout + sizeof(ATA_PASS_THROUGH_EX);
	int is4k = s_wpi_devices[device_index].device_parameters.is_4k;
	int is_boot_63 = s_wpi_devices[device_index].device_parameters.is_boot_63;
	
	unsigned long val;
	
	/* emulate sector size information */
	ptmp = pstart + ATA_IDENT_LOG_PHYS_OFFSET*2;
	if (is4k) {
		printf("emulating Identify 4k drive \n");
		val =0x6003;
		fr_WORD ( ptmp,  val);
		ptmp = pstart + ATA_IDENT_SECTOR_ALIGN_OFFSET*2;
		val =0;
		fr_WORD ( ptmp,  val);
	}
	else {
		printf("emulating Identify 512 drive \n");
		val = 0x00;
		fr_WORD ( ptmp,  val);
	}
	/* emulate WRITE_UNC_EXT supported*/
	ptmp = pstart + ATA_IDENT_FEAT_SUP_3_OFFSET*2;
	val = 0x6000 | ATA_IDENT_FEAT_SUP_3_UNC;
	fr_WORD ( ptmp,  val);

	/* set sector per tracks that will be used for partition start */
	ptmp = pstart + ATA_IDENT_SEC_PER_TRACK_OFFSET*2;
	val = 64;
	if (is_boot_63) {
		val = 63;
	}
	fr_WORD ( ptmp,  val);
	
	/* set the ATA status */
	pAPTout->CurrentTaskFile[6] = 0x50;

	return 1;
}
#define ATA_WRITE_UNC_EXT	0x45 /* Write pseudo uncorrectable error */

/*-------------------------------------------------*/
static int emulate_ATA(ATA_PASS_THROUGH_EX *pAPTin, ATA_PASS_THROUGH_EX *pAPTout, int device_index, unsigned long  *BytesReturned)
{
	int retval = 0;	/* init error value */
	int is_ATA_supported = s_wpi_devices[device_index].device_parameters.is_ATA_supported;

	if (!is_ATA_supported) {
		return retval;
	}

	if (pAPTin->CurrentTaskFile[6] == WIN_IDENTIFY) {
		retval = emulate_Identify(pAPTout, device_index);
		*BytesReturned = 512 + sizeof(ATA_PASS_THROUGH_EX);
	}
	else if (pAPTin->CurrentTaskFile[6] == ATA_WRITE_UNC_EXT) {
		retval = emulate_WRITE_UNC_EXT(pAPTin, pAPTout, device_index);
		*BytesReturned = sizeof(ATA_PASS_THROUGH_EX);
	}
	else if (pAPTin->CurrentTaskFile[6] == WIN_VERIFY_EXT) {
		retval = emulate_Read_Verify_EXT(pAPTin, pAPTout, device_index);
		*BytesReturned = sizeof(ATA_PASS_THROUGH_EX);
	}
	else if (pAPTin->CurrentTaskFile[6] == WIN_SLEEPNOW1) {
		retval = XTVFS_SIM_disconnectDisk(device_index);
		*BytesReturned = sizeof(ATA_PASS_THROUGH_EX);
	}
	return retval;
}


int XTVFS_SIM_InsertBadSector(int device_index, XSECTOR lba)
{
	int i;
	XSECTOR maxLba;
	if (s_wpi_devices[device_index].device_parameters.is_4k)
	{
		lba = (lba/8)*8;
		maxLba = lba + 8;
	}
	else
	{
		maxLba = lba + 1;
	}

	for ( ; lba < maxLba; lba++)
	{
		i = s_wpi_devices[device_index].device_parameters.SIM_BadSector_Count;
		s_wpi_devices[device_index].device_parameters.SIM_BadSector_Count++;
		s_wpi_devices[device_index].device_parameters.SIM_BadSector[i] = lba;
	}
	return i;

}

static void XTVFS_SIM_Reset(int device_index)
{
	int i;
	if (device_index == -1)
	{
		for (i=0; i < WPI_MAX_DEVICES; i++)
		{
			s_wpi_devices[i].device_parameters.SIM_BadSector_Count = 0;
		}
	}
	else
	{
		s_wpi_devices[device_index].device_parameters.SIM_BadSector_Count = 0;
	}
}

/* offset is bytes to have easy interface to read function */
static int  XTVFS_SIM_ContainsBadSector(int device_index, off_t offset, int length)
{
	int i, bad_count, flag = 0;
	XSECTOR firstLba = (XSECTOR)(offset / 512);
	XSECTOR lastLba = (XSECTOR)((offset + length + 511) / 512);

	/*translate offset to lba*/
	bad_count = s_wpi_devices[device_index].device_parameters.SIM_BadSector_Count;

	for (i = 0; i < bad_count && !flag; i++)
	{
		if (s_wpi_devices[device_index].device_parameters.SIM_BadSector[i] >= firstLba &&
			s_wpi_devices[device_index].device_parameters.SIM_BadSector[i] < lastLba)
		{
			flag++;
			break;
		}
	}
	return flag;

}
static int  XTVFS_SIM_RemoveBadSector(int device_index, off_t offset, int length)
{
	int i = 0, flag = 0;

	/*translate offset to lba*/
	XSECTOR firstLba = (unsigned long)(offset) / 512;
	XSECTOR lastLba = (unsigned long)(offset + length + 511) / 512;

	int badSectorCount = s_wpi_devices[device_index].device_parameters.SIM_BadSector_Count;
	if (!badSectorCount)
	{
		return 0;
	}
	while (i < (badSectorCount))
	{
		if (s_wpi_devices[device_index].device_parameters.SIM_BadSector[i] >= firstLba &&
			s_wpi_devices[device_index].device_parameters.SIM_BadSector[i] < lastLba)
		{
			flag++;
			s_wpi_devices[device_index].device_parameters.SIM_BadSector[i] = 
				s_wpi_devices[device_index].device_parameters.SIM_BadSector[badSectorCount-1];
			badSectorCount--;
		}
		else
		{
			i++;
		}
	}
	s_wpi_devices[device_index].device_parameters.SIM_BadSector_Count = badSectorCount;
	return flag;
}
/*simulate turn off the external disk.*/
static int  XTVFS_SIM_disconnectDisk(int device_index)
{
	s_wpi_devices[device_index].device_parameters.is_disk_Disconneted = 1;
	return 1;

}

/*simulate connect external disk.*/
static int  XTVFS_SIM_connectDisk(int device_index)
{
	s_wpi_devices[device_index].device_parameters.is_disk_Disconneted = 0;
	return 0;

}

/*check if the external disk is connected.*/
static int  XTVFS_SIM_IsDiskDisconnected(int device_index)
{
	return s_wpi_devices[device_index].device_parameters.is_disk_Disconneted;
}


/*========================================================================*/
int SparseFileSupported(LPCTSTR fileName)
{
    unsigned long flags;

    GetVolumeInformation(fileName, NULL, MAX_PATH, NULL, NULL, &flags, NULL, MAX_PATH);

   if(flags & FILE_SUPPORTS_SPARSE_FILES) {
	   return TRUE;
   }
   return FALSE;

}

HANDLE SparseCreateFile(LPCTSTR fileName, unsigned long dwDesiredAccess, unsigned long dwShareMode)
{
   unsigned long tmp;

    HANDLE fd;
		
	fd = CreateFile(fileName, dwDesiredAccess, dwShareMode, NULL, 
                                    OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0); /*  CREATE_ALWAYS or OPEN_ALWAYS? */
    if (fd != INVALID_HANDLE_VALUE) {
	    DeviceIoControl(fd, FSCTL_SET_SPARSE, NULL, 0, NULL,  0, &tmp, NULL);
	}
    return fd;
}

unsigned long SparseSetZero(HANDLE fd, off_t start, off_t size)
{
   unsigned long tmp;
   FILE_ZERO_DATA_INFORMATION zinfo;
   BOOL status;


	zinfo.FileOffset.QuadPart = start;
    zinfo.BeyondFinalZero.QuadPart = start + size;    
    // Set the zero range
    SetLastError(0);
    status = DeviceIoControl(fd, FSCTL_SET_ZERO_DATA, &zinfo, sizeof(zinfo), 
								NULL, 0, &tmp, NULL);
	tmp = 0;
	if (!status) {
        tmp = GetLastError();
    }
        return(tmp); //return the error value
}

static void PrintErrorOnTrue(int expression, char* str)
{ 
	if (expression) { 
		XDBG_Printf(str); 
		PrintErrorMessage();
	}
}


