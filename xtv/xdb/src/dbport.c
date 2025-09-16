/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this  code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
  \Implementation Details:

** 1. in case of failure, the specific error that occcured can be
**    retrieved by calling SAM_GetLastError()/XTVFS_GetLastError()

\*****************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */

//#define PROFILE_DISK_ACCESS

#ifdef PROFILE_DISK_ACCESS
#include <sys/time.h>
#endif

#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <dirent.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#endif /* XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT */

/* project include files */
#include "xdebug_ng.h"
#include <xporting.h>
#include <xtvfsapi.h>
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
#include <sam.h>
#endif
#include "xdb_common.h"
#include "dbpower.h"
#include "xutils.h"
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#include "deviceman.h"
#endif

/* For vSTB malloc should not be replaced with xmalloc and free should not be replaced with xcfree */
#ifndef ENABLE_VSTB_PROFILE
#include <xmalloc.h>
#endif /*  ENABLE_VSTB_PROFILE   */

/******************************************************************************\
  \Definitions
\******************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XDB)
/* Number of sectors allocated in zeroes array */
#define DBPORT_NUM_ZERO_SECTORS (8)


#define DBPORT_MEM_ALIGN(buff, mem_align_mask)									\
		((XCHAR *)(((XULONG)(buff) + (mem_align_mask)) & (~(mem_align_mask))))

#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
/*The expectation is that /dev/sda2 partition will be mounted as /mnt/lnxpart*/
#define EXT2_MOUNT_PATH    "/mnt/lnxpart/"
typedef int HANDLE;
#endif /* XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT */

#ifdef PROFILE_DISK_ACCESS

#define MAX_TASKS (256+2)

static unsigned int is_profiler_inited;

/* Should this report be divided into files per task */
typedef struct __task
{
	unsigned int is_valid; /*is this entry valid ?  to be used in printing */
	unsigned long written_bytes;
	unsigned long read_bytes;
	unsigned long sought_bytes; /* we always get seek calls from offset=0 */
	unsigned long w_time;
	unsigned long r_time;
	unsigned long s_time;
	unsigned long f_time;
} task;

static task tasks[MAX_TASKS];

#define ENSURE_PROFILER_INIT {\
if(!is_profiler_inited)\
{\
	printf("Init-ing our profiler\n");\
	is_profiler_inited=1;\
}\
}

#endif /* PROFILE_DISK_ACCESS */
/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Variables
\******************************************************************************/
extern XDB_DEVICE xdb_dev[XDB_DEVICE_LAST];

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

static XSTATUS DbportGetFullName(
	char			*filename,
	XDB_DEVICE_TYPE	device_type,
	char			*pFullName);
/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*===========================================================================*/

static XSTATUS DbportGetFullName(
	char			*filename,
	XDB_DEVICE_TYPE	device_type,
	char			*pFullName)
{

	XSTATUS	status = X_OK;

	int len = strlen(filename);
        int drive_letter_len = strlen((char*)xdb_dev[device_type].p_info->drive_letter);

#ifdef XTVSER_FEATURE_USE_TMPFS
        strcpy(pFullName,filename);
#else
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	memset(pFullName,'\0',strlen(pFullName));

	strcpy(pFullName, DEVICEMAN_GetPVRPath());

	strcat(pFullName,filename);
#else
#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
	/* the full path to the file should be less than TBL_MAX_NAME,
	because we need at least one additional byte for zero-terminator */
	if((drive_letter_len <= XDB_MAX_DRIVE_LETTER_LENGTH) && ((len+drive_letter_len) < TBL_MAX_NAME))
	{
		memcpy(pFullName, xdb_dev[device_type].p_info->drive_letter, drive_letter_len);
		memcpy(pFullName + drive_letter_len, filename, len);
		pFullName[drive_letter_len + len] = '\0';
	}
#else
	memset(pFullName,'\0',strlen(pFullName));
	strcpy(pFullName,EXT2_MOUNT_PATH);
	strcat(pFullName,filename);
#endif
#endif
#endif
	return	status;
}

XULONG DBPORT_CurrentTaskID()
{
	return X_NDS_OS_Get_Task_Handle();
}

XSTATUS DBPORT_FileSize(
	DBPORT_FILE_HANDLE	fh,
	XULONG				*size,
	XDB_DEVICE_TYPE device_type
)
{

#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
	XI64			fSize;
	XLONG			phigh;
	XSTATUS			status;
	XSTATUS			fatal_stat;

	DBPOWER_ON(device_type)
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	status = SAM_GetSize(XDB_SAM_CLIENT_ID,fh,&fSize);
#else
        status = XTVFS_GetSize((xtvfsFile)fh, &fSize);
#endif

	if ((status != X_OK) && XUTIL_IsInCriticalState()) {
		if (status != X_ERROR)
			fatal_stat = status;
		else
			fatal_stat = XDB_ERR_GET_SIZE_FAILED;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
		XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"SAM_GetSize failed");
#else
                XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_GetSize failed");
#endif
    }

	if (!status) {
		XI64GetLong(&(fSize), &phigh, size);
	}

	DBPOWER_RESTORE(device_type)
#else
    XSTATUS			status = X_OK;
	XSTATUS			fatal_stat;
    struct stat buff;

	DBPOWER_ON(device_type)

    if( 0 != fstat(fh,&buff))
    {
		fatal_stat = XDB_ERR_GET_SIZE_FAILED;
		status = X_ERROR;
		XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_GetSize failed");
	}

	if (!status)
	{
		*size = buff.st_size;
	}
	DBPOWER_RESTORE(device_type)
#endif
	return (status);
}

/*===========================================================================*/
XULONG DBPORT_GetTicksPerSecond(void) {
	return X_NDS_OS_Time_Tick_Per_Sec();
}

/*===========================================================================*/
XULONG DBPORT_GetCurrentTicks(void) {
	return X_NDS_OS_Get_Time_In_Ticks();
}

#ifdef PROFILE_DISK_ACCESS
static unsigned long timevaldiff(struct timeval * end, struct timeval * start) {

	unsigned long t_sec = 0;
	unsigned long t_usec = 0;

	if(end->tv_sec >= start->tv_sec )
	{

    	if(end->tv_sec > start->tv_sec || end->tv_usec >= start->tv_usec)
		{
			t_sec  = end->tv_sec - start->tv_sec;
			if(end->tv_usec < start->tv_usec)
			{
				t_sec--;
				/*Calcuation in micro seconds*/
				t_usec = 1000*1000 - (start->tv_usec-end->tv_usec);
			}
			else
				t_usec = end->tv_usec - start->tv_usec;
		}
		else
		{
			/*wrap around ?! */
			printf("PROFILE_DISK_ACCESS: how did we get here?!\n");
			assert(0);
		}
	}
	else
	{
			/*wrap around ?! */
		printf("PROFILE_DISK_ACCESS: how did we get here?!\n");
		assert(0);

	}
	/* FIXME : DIFF of moer than 2500 seconds can not be returned. But if u want to return more than 2500 seconds here, you have a bigger problem.*/
    return (t_sec*1000*1000 + t_usec);

}
#endif

/*===========================================================================*/
XSTATUS DBPORT_FileOpen(
	char				*filename,
	DBPORT_FILE_HANDLE	*_fh,
	XBOOL				failure_is_critical,
	XDB_DEVICE_TYPE		device_type
)
{
	XDEBUG_DEFINE_FUNC(DBPORT_FileOpen)
#ifdef PROFILE_DISK_ACCESS
		XULONG st = 0;
		XULONG et = 0;
		unsigned long sec = 0;
		unsigned char task = OSGetTaskID();
		struct timeval sval;
		struct timeval eval;
		gettimeofday(&sval, 0);
#endif








#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
	XSTATUS		status;
	XSTATUS     fatal_stat;
#ifdef ENABLE_LP64_SUPPORT
	XLONG fh;
#else
	xtvfsFile	fh;
#endif
	char pFullName[TBL_MAX_NAME];
	pFullName[0]=0;
	DBPOWER_ON(device_type)

	DbportGetFullName(filename, device_type, pFullName);
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
    status = SAM_Open(XDB_SAM_CLIENT_ID,pFullName,SAM_MODE_RDWR,0,&fh);
#else
    status = XTVFS_Open((char *) pFullName, XFS_MODE_RDWR, 0, &fh);
#endif

#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	if (status == SAM_OK)
#else
        if (status == XTVFS_SUCCEED)
#endif
        {
		status = X_OK;
		*_fh = (DBPORT_FILE_HANDLE)fh;

#ifdef PROFILE_DISK_ACCESS

			printf("PROFILE_DISK_ACCESS: open of %s done. Handle: %u\n", pFullName, fh);

#endif
	}
	else {
		if (XUTIL_IsInCriticalState() && failure_is_critical) {

			if (status != X_ERROR)
				fatal_stat = status;
			else
				fatal_stat = XDB_ERR_OPEN_FAILED;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
			XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"SAM_FileOpen failed");
#else
                        XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_FileOpen failed");
#endif
		}
		status = X_ERROR;
		*_fh = DBPORT_FILE_HANDLE_ILLEGAL;
	}


#else
	HANDLE fh = 0;
	XSTATUS		status = X_OK;
	XSTATUS     fatal_stat = X_OK;
	char pFullName[TBL_MAX_NAME] = "\0";

	DBPOWER_ON(device_type)

	DbportGetFullName(filename, device_type, pFullName);

	XDEBUG_LOW_REPORT_1(0u, "before open of %s", pFullName);

	fh = open(pFullName,O_RDWR); // changed back here

	XDEBUG_LOW_REPORT_2(0u, "after open of %s fh = %d", pFullName, fh);

	if( -1 == fh )
	{
		if (XUTIL_IsInCriticalState())
		{
			if (status != X_ERROR)
				fatal_stat = status;
			else
				fatal_stat = XDB_ERR_OPEN_FAILED;

			XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_FileOpen failed");
		}

		status = X_ERROR;
		*_fh = DBPORT_FILE_HANDLE_ILLEGAL;
	}
	else
	{
		status = X_OK;
		*_fh = (DBPORT_FILE_HANDLE)fh;

#ifdef PROFILE_DISK_ACCESS
	printf("PROFILE_DISK_ACCESS: open of %s done. Handle: %u\n", pFullName, fh);

#endif
	}
#endif
	DBPOWER_RESTORE(device_type)

#ifdef PROFILE_DISK_ACCESS
	gettimeofday(&eval, 0);

	printf("PROFILE_DISK_ACCESS: open of %s done in: %lu in task = %d\n", pFullName, timevaldiff(&eval, &sval), task);

#endif
	return (status);
}

/*===========================================================================*/
XSTATUS DBPORT_FileCreate(
	char				*filename,
	DBPORT_FILE_HANDLE	*_fh,
	XDB_DEVICE_TYPE		device_type
)
{
XDEBUG_DEFINE_FUNC(DBPORT_FileCreate)
#ifdef PROFILE_DISK_ACCESS
			XULONG st = 0;
			XULONG et = 0;
			struct timeval sval;
			struct timeval eval;
			gettimeofday(&sval, 0);
			unsigned char task = OSGetTaskID();
#endif



#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
	XSTATUS		status;
	XSTATUS     fatal_stat;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
#ifdef ENABLE_LP64_SUPPORT
        XLONG   fh;
#else
        samFileHandle   fh;
#endif
#else
	xtvfsFile	fh;
#endif
	char pFullName[TBL_MAX_NAME];

	DBPOWER_ON(device_type)


	DbportGetFullName(filename, device_type, pFullName);
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	status = SAM_Open(XDB_SAM_CLIENT_ID,pFullName,SAM_MODE_RDWR|SAM_MODE_CREATE|SAM_MODE_TRUNCATE,0,&fh);
#else
        status = XTVFS_Open((char *) pFullName, XFS_MODE_RDWR|XFS_MODE_CREATE|XFS_MODE_TRUNCATE, 0, &fh);
#endif

#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	if (status == SAM_OK)
#else
        if (status == XTVFS_SUCCEED)
#endif
        {

		status = X_OK;
		*_fh = (DBPORT_FILE_HANDLE)fh;
#ifdef PROFILE_DISK_ACCESS

			printf("PROFILE_DISK_ACCESS: create of %s done. Handle: %u\n", pFullName, fh);

#endif

	} else {

		if (XUTIL_IsInCriticalState()) {

			if (status != X_ERROR)
				fatal_stat = status;
			else
				fatal_stat = XDB_ERR_OPEN_FAILED;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
                        XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"SAM_FileOpen failed");
#else
			XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_FileOpen failed");
#endif
		}

		status = X_ERROR;
		*_fh = DBPORT_FILE_HANDLE_ILLEGAL;
	}


#else
	HANDLE fh = 0;
	XSTATUS		status = X_OK;
	XSTATUS     fatal_stat = X_OK;
	char pFullName[TBL_MAX_NAME] = "\0";

	DBPOWER_ON(device_type)
	DbportGetFullName(filename, device_type, pFullName);

	XDEBUG_LOW_REPORT_2(0u, "before open of %s fh = %d", pFullName, fh);

	fh = open(pFullName,O_CREAT|O_RDWR);

	XDEBUG_LOW_REPORT_3(0u, "after open of %s fh = %d status = %d", pFullName, fh, status);

	if( -1 == fh )
	{
		if (XUTIL_IsInCriticalState())
		{
			if (status != X_ERROR)
				fatal_stat = status;
			else
				fatal_stat = XDB_ERR_OPEN_FAILED;

			XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_FileOpen failed");
		}

		status = X_ERROR;
		*_fh = DBPORT_FILE_HANDLE_ILLEGAL;
		XDEBUG_LOW_REPORT_3(0u, "after open of %s fh = %d status = %d", pFullName, fh, status);
	}
	else
	{
		status = X_OK;
		*_fh = (DBPORT_FILE_HANDLE)fh;
#ifdef PROFILE_DISK_ACCESS

			printf("PROFILE_DISK_ACCESS: create of %s done. Handle: %u\n", pFullName, fh);

#endif
		XDEBUG_LOW_REPORT_3(0u, "after open of %s fh = %d status = %d", pFullName, fh, status);
	}
#endif
	DBPOWER_RESTORE(device_type)

#ifdef PROFILE_DISK_ACCESS
		gettimeofday(&eval, 0);
		printf("PROFILE_DISK_ACCESS: create of %s done in: %lu in task = %d\n", pFullName, timevaldiff(&eval, &sval), task);

#endif

	XDEBUG_LOW_REPORT_3(0u, "after open of %s fh = %d status = %d", pFullName, fh, status);
	return status;
}

/*===========================================================================*/
XSTATUS DBPORT_FileDelete(char *filename,
	XDB_DEVICE_TYPE		device_type)
{
	XSTATUS status = X_OK;
	XSTATUS fatal_stat;
	char pFullName[TBL_MAX_NAME];

	DBPOWER_ON(device_type)
#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT


	DbportGetFullName(filename, device_type, pFullName);
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	status = SAM_Delete(XDB_SAM_CLIENT_ID,pFullName);
#else
        status = XTVFS_Delete((char *) pFullName);
#endif
	if ((status != X_OK) && XUTIL_IsInCriticalState()) {
		if (status != X_ERROR)
			fatal_stat = status;
		else
			fatal_stat = XDB_ERR_DELETE_FAILED;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
		XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"SAM_Delete failed");
#else
        XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_Delete failed");
#endif
    }


#else
	DbportGetFullName(filename, device_type, pFullName);
	status = remove(pFullName);
	if ((status != X_OK) && XUTIL_IsInCriticalState())
	{
		if (status != X_ERROR)
			fatal_stat = status;
		else
			fatal_stat = XDB_ERR_DELETE_FAILED;

		XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_Delete failed");
	}
#endif
	DBPOWER_RESTORE(device_type)
	return (status);
}

/*===========================================================================*/
XSTATUS DBPORT_FileRename(char *filename, char *newname,
						  XDB_DEVICE_TYPE		device_type)
{
	XSTATUS status = X_OK;
	XSTATUS fatal_stat;
	char pFullName[TBL_MAX_NAME] = "\0";
	char pNewFullName[TBL_MAX_NAME] = "\0";

#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
	char cmd[255] = "mv -f ";
	int sys_retval =0 ;
	int rename_retval =0 ;
#endif

	DBPOWER_ON(device_type)

#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT


	DbportGetFullName(filename, device_type, pFullName);
	DbportGetFullName(newname, device_type, pNewFullName);
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	status = SAM_Rename(XDB_SAM_CLIENT_ID,pFullName,pNewFullName);
#else
        status = XTVFS_Rename((char *) pFullName, (char *) pNewFullName);
#endif
#else

	XDEBUG_DEFINE_FUNC(DBPORT_FileRename)
	DbportGetFullName(filename, device_type, pFullName);
	DbportGetFullName(newname, device_type, pNewFullName);
	rename_retval = rename(pFullName, pNewFullName);
	if (-1 == rename_retval)
		perror("rename(pFullName, pNewFullName)");

	XDEBUG_LOW_REPORT_1(0u, "rename lib func ret = %d", rename_retval);

#endif
	if ((status != X_OK) && XUTIL_IsInCriticalState()) {
		if (status != X_ERROR)
			fatal_stat = status;
		else
			fatal_stat = XDB_ERR_RENAME_FAILED;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
		XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"SAM_Rename failed");
#else
        XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_Rename failed");
#endif
    }

	DBPOWER_RESTORE(device_type)

	return (status);
}

/*===========================================================================*/
/*
** If len is 0, X_OK is returned, and the file remains untouched.
** XTVFS_Write returns -1 on failure, and otherwise, the number
** of bytes written, even if it is less than len. Both cases are considered
** errors here.
*/
XSTATUS DBPORT_FileWrite(
	DBPORT_FILE_HANDLE	fh,
	XCHAR				*data,
	XULONG				len,
	XDB_DEVICE_TYPE		device_type
)
{

	XDEBUG_DEFINE_FUNC(DBPORT_FileWrite)
#ifdef PROFILE_DISK_ACCESS
		XBOOL flag = XTRUE;
		unsigned char task = OSGetTaskID();
		struct timeval sval;
		struct timeval eval;
#endif
	XSTATUS status = X_OK;
	XSTATUS fatal_stat;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	XLONG  bytesWritten = 0;
#else
        XULONG  bytesWritten = 0;
#endif



	DBPOWER_ON(device_type)

#ifdef PROFILE_DISK_ACCESS
		gettimeofday(&sval, 0);
#endif


#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT


	if(len > 0){
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	    status = SAM_Write(XDB_SAM_CLIENT_ID,fh, data,(XLONG) len,&bytesWritten);
#else
            bytesWritten = (XULONG)XTVFS_Write((xtvfsFile)fh, (char *) data, (int)len, (XTVFS_Trans)(-1));
#endif
        if((status == X_OK) && ((bytesWritten == (XULONG)(-1)) || (bytesWritten < len))) {
			status = XTVFS_ERROR;

	        if (XUTIL_IsInCriticalState()) {
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
			fatal_stat = SAM_GetLastError();
#else
                        fatal_stat = XTVFS_GetLastError();
#endif

        		if (fatal_stat == X_ERROR)
					fatal_stat = XDB_ERR_WRITE_FAILED;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
		        XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"SAM_Write failed");
#else
                XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_Write failed");
#endif
			}

#ifdef PROFILE_DISK_ACCESS
			flag = XFALSE;
#endif
        }


        }


#else /* XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT */

	if(len > 0){
		bytesWritten = write(fh,data,len);
		if( bytesWritten < len )
		{
			status = X_ERROR;
			if (XUTIL_IsInCriticalState())
			{
				/* TODO: What is the closest equivalent return value of read/write that we can use instead of XTVFS_GetLastError() ??  */
//				fatal_stat = XTVFS_GetLastError();
//				if (fatal_stat == X_ERROR)
				fatal_stat = XDB_ERR_WRITE_FAILED;
				XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_Write failed");
	}
#ifdef PROFILE_DISK_ACCESS
			flag = XFALSE;
#endif
		}
	}
#endif /* XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT */

#ifdef PROFILE_DISK_ACCESS
	if (flag == XTRUE)
	{
		gettimeofday(&eval, 0);
		tasks[task].is_valid = 1;
		tasks[task].written_bytes += len;
		tasks[task].w_time+= timevaldiff(&eval, &sval);
	}
#endif

	DBPOWER_RESTORE(device_type)

	XDEBUG_HIGH_REPORT_4(0u, "write done fh = %d data = 0x%x len =%d bytesRead = %d", fh, data, len, bytesWritten);

	return (status);
}

/*===========================================================================*/
/*
** If len is 0, the return value is X_OK, and data remains untouched.
** XTVFS_Read return 0xffff on error, or number of bytes read,
** which may be less than len. Both these cases are considered
** errors here.
*/
XSTATUS DBPORT_FileRead(
	DBPORT_FILE_HANDLE	fh,
	XCHAR				*data,
	XULONG				len,
	XDB_DEVICE_TYPE		device_type
)
{
	XDEBUG_DEFINE_FUNC(DBPORT_FileRead)
#ifdef PROFILE_DISK_ACCESS
		XBOOL flag = XTRUE;
		unsigned char task = OSGetTaskID();
		struct timeval sval;
		struct timeval eval;
#endif

	XSTATUS status = X_OK;
	XSTATUS fatal_stat;
	XULONG  bytesRead;


	DBPOWER_ON(device_type)


#ifdef PROFILE_DISK_ACCESS
			gettimeofday(&sval, 0);
#endif

#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT


	if(len > 0){
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
		status = SAM_Read(XDB_SAM_CLIENT_ID,fh, (char * )data, (XLONG)len,&bytesRead);
#else
                bytesRead = XTVFS_Read((xtvfsFile)fh, (char *) data, (int)len);
#endif
        if((status == X_OK) && ((bytesRead == (XULONG)(-1)) || (bytesRead < len))) {
			status = XTVFS_ERROR;

	        if (XUTIL_IsInCriticalState()) {
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
			fatal_stat = SAM_GetLastError();
#else
            fatal_stat = XTVFS_GetLastError();
#endif

        		if (fatal_stat == X_ERROR)
					fatal_stat = XDB_ERR_READ_FAILED;

		        XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_Read failed");
	/* Don't profile the error cases */
#ifdef PROFILE_DISK_ACCESS
					flag = XFALSE;
#endif
			}
        }
	}


#else /* XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT */
	if(len > 0){
		bytesRead = read(fh,data,len);
		if((bytesRead < len)||(bytesRead == (XULONG)(-1)))
		{
			status = X_ERROR;
			/* TODO: According to dbport logic we need to set fatal  error here. */
#ifdef PROFILE_DISK_ACCESS
			flag = XFALSE;
#endif
		}

		}

#endif /* XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT */

#ifdef PROFILE_DISK_ACCESS

	if (XTRUE == flag)
	{
		gettimeofday(&eval, 0);
		tasks[task].is_valid = 1;
		tasks[task].read_bytes += len;
		tasks[task].r_time+= timevaldiff(&eval, &sval);
	}

#endif



	DBPOWER_RESTORE(device_type)

	XDEBUG_HIGH_REPORT_4(0u, "read done fh = %d data = 0x%x len =%d bytesRead = %d", fh, data, len, bytesRead);


	return (status);
}

/*===========================================================================*/
XSTATUS DBPORT_FileClose
(
	DBPORT_FILE_HANDLE	fh,
	XDB_DEVICE_TYPE		device_type
)
{
	XSTATUS status;
	XSTATUS fatal_stat;

	DBPOWER_ON(device_type)
#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	status = SAM_Close(XDB_SAM_CLIENT_ID,fh);
#else
        status = XTVFS_Close((xtvfsFile)fh);
#endif
#else
	status = close(fh);
#endif
	if ((status != X_OK) && XUTIL_IsInCriticalState()) {
		if (status != X_ERROR)
			fatal_stat = status;
		else
			fatal_stat = XDB_ERR_CLOSE_FAILED;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
		XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"SAM_Close failed");
#else
                XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_Close failed");
#endif
    }

	DBPOWER_RESTORE(device_type)

	return (status);
}


/*===========================================================================*/
/*
** If the file handle passed in to this function is 0, all FAT
** is flushed. (Because that is what happens if the handle passed
** to XTVFS_Flush is -1). This should never happen, since the file handles
** returned from this porting layer are always > 0.
*/
XSTATUS DBPORT_FileFlush
(
	DBPORT_FILE_HANDLE	fh,
	XDB_DEVICE_TYPE		device_type
)
{
	XDEBUG_DEFINE_FUNC(DBPORT_FileFlush)

#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
	int fsync_retval = 0;
#endif
	XSTATUS status = X_OK;


/* TODO: All of the profiler specific code can be put in big macros */
#ifdef PROFILE_DISK_ACCESS
		unsigned char task = OSGetTaskID();
		struct timeval sval;
		struct timeval eval;
#endif

	DBPOWER_ON(device_type)

/* TODO: This can be a macro called fillup startval */
#ifdef PROFILE_DISK_ACCESS
	gettimeofday(&sval, 0);
#endif

#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	status = SAM_Flush(XDB_SAM_CLIENT_ID,fh);
#else
        status = XTVFS_Flush((xtvfsFile)fh);
#endif
/* Flushing failure shouldn't cause fatal error status */


#else
	fsync_retval = fsync(fh);
	if (-1 == fsync_retval)
	{
		XDEBUG_LOW_REPORT_1(0u, "fysnc failed because of %s", strerror(errno));
		XDEBUG_LOW_REPORT_0(0u, "But this error is ignored");
		status = X_ERROR;
		XDEBUG_ASSERT (status == X_OK);
	}
#endif /* XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT */

/* for profiling flush, there is no need for checking status */

#ifdef PROFILE_DISK_ACCESS
			gettimeofday(&eval, 0);
			tasks[task].is_valid = 1;
			tasks[task].f_time += timevaldiff(&eval, &sval);
#endif

	DBPOWER_RESTORE(device_type)
	return (status);
}

/*===========================================================================*/
XSTATUS DBPORT_FileSeek
(
	DBPORT_FILE_HANDLE	fh,
	XULONG				offset,
	XDB_DEVICE_TYPE		device_type
)
{
    XDEBUG_DEFINE_FUNC(DBPORT_FileSeek)
#ifdef PROFILE_DISK_ACCESS
		unsigned char task = OSGetTaskID();
		struct timeval sval;
		struct timeval eval;
#endif


	XSTATUS status = X_OK;
	XSTATUS	fatal_stat = X_OK;

#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
	XI64    fSize, offset64;
#endif

	DBPOWER_ON(device_type)

#ifdef PROFILE_DISK_ACCESS
		gettimeofday(&sval, 0);
#endif


#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
	XI64SetLong(&offset64, 0L, offset);
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	status = SAM_Seek(XDB_SAM_CLIENT_ID,fh,&offset64,SAM_SEEK_MODE_SET,&fSize);
#else
    status = XTVFS_Seek((xtvfsFile)fh, &offset64, XFS_SEEK_MODE_SET, &fSize);
#endif

#else /* XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT */
	if( -1 == lseek(fh,(off_t)offset,SEEK_SET))
	{
		status = X_ERROR;
	}

#endif /* XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT */


#ifdef PROFILE_DISK_ACCESS
	if (status == X_OK)
	{
		gettimeofday(&eval, 0);
		tasks[task].is_valid = 1;
		tasks[task].sought_bytes += offset;
		tasks[task].s_time+= timevaldiff(&eval, &sval);
	}
#endif

	XDEBUG_HIGH_REPORT_3(0u, "lseek done fh = %d offset = %d status =%d ", fh, offset, status);

	if ((status != X_OK) && XUTIL_IsInCriticalState()) {
		if (status != X_ERROR)
			fatal_stat = status;
		else
			fatal_stat = XDB_ERR_SEEK_FAILED;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)

        XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"SAM_Seek failed");
#else

		XUTIL_SetFatalErrorInfo (fatal_stat, (XSTRING)"XTVFS_Seek failed");
#endif
    }


	DBPOWER_RESTORE(device_type)


	return (status);
}

/*===========================================================================*/
#ifdef PROFILE_DISK_ACCESS
void printstats(void)
{
	/*TODO: further cut down this loop ? */

	int task;
	printf("\n********** dumping DB port profiler stats\n\r");
	for(task = 0; task < MAX_TASKS ; task++)
	{
		if (tasks[task].is_valid == 1)
		{
			printf("\nFor task %d : \n", task);
			printf("\n");
			printf("READs 	: %lu bytes in %lu micro sec\n", tasks[task].read_bytes, tasks[task].r_time);
			printf("WRITEs	: %lu bytes in %lu micro sec\n", tasks[task].written_bytes, tasks[task].w_time);
			printf("SEEKs 	: %lu bytes in %lu micro sec\n", tasks[task].sought_bytes, tasks[task].s_time);
			printf("FLUSHes : total of %lu micro sec\n", tasks[task].f_time);

		}
	}
	printf("********** DONE dumping DB port profiler stats\n\r");
	return;
}

void clearstats(void)
{
	/*TODO: further cut down this loop ? */

	int task;
	printf("\n********** clearing DB port profiler stats \n\r");
	for(task = 0; task < MAX_TASKS ; task++)
	{
		if (tasks[task].is_valid == 1)
		{
			tasks[task].read_bytes = 0;
			tasks[task].r_time = 0;
			tasks[task].written_bytes = 0;
			tasks[task].w_time	= 0;
			tasks[task].sought_bytes  = 0;
			tasks[task].s_time	= 0;
			tasks[task].f_time	= 0;
		}
		/* set all tasks to not valid when we clear counters*/
		tasks[task].is_valid = 0;
	}
	return;
}


#endif
/*===========================================================================*/


/*===========================================================================*/
void *DBPORT_Calloc(size_t sz, size_t recs)
{
#ifdef ENABLE_VSTB_PROFILE
    void * ptr = malloc(sz *recs);
#else
    void * ptr = xcalloc(sz, recs);
#endif
    memset(ptr, 0, sz*recs);
    return (ptr);
}

void DBPORT_Free(void *ptr)
{
#ifdef ENABLE_VSTB_PROFILE
    free(ptr);
#else
    xcfree(ptr);
#endif
}


/*===========================================================================*/
XSTATUS DBPORT_FileWriteZeros(
	DBPORT_FILE_HANDLE	fh,
	XULONG				len,
	XDB_DEVICE_TYPE		device_type
)
{
	XDEBUG_DEFINE_FUNC(DBPORT_FileWriteZeros)

	XSTATUS	status = XSTATUS_OK;
	static  XCHAR		*zeros = XNULL; /* a buffer containing zeroes */
	static XULONG 		zeros_size = 0; /* size of zeros array */
	XULONG	num = 0;    /* number of bytes written */
	XULONG sector_size = 0; /* XTVFS sector size */
	static XULONG mem_align_mask = 0; /* XTVFS memory alignment mask */

	/* if this is the first time entring this function */
	if (zeros == XNULL) {
		/* Allocate buffer for zeroes array */
		status = DBPORT_GetFileMemoryAlignment (&mem_align_mask);
		XERR_OK_GO(status);
		status = DBPORT_GetFileSectorSize (&sector_size);
		XERR_OK_GO(status);
		zeros_size = mem_align_mask + sector_size * DBPORT_NUM_ZERO_SECTORS;
		zeros = DBPORT_Calloc ((size_t)zeros_size, 1);
		if (zeros == XNULL) {
			XDEBUG_ASSERT_ZERO("Failed to allocate memory");
			XERR_RAISE(status, XDB_ERR_MALLOC_FAILED);
		}
		/* fill array with zeros */
		memset(zeros, 0, (size_t)zeros_size);
	}

	/* Fill file with zeros */
	while ((len > 0) && !status) {

		num = XMIN(zeros_size - mem_align_mask, len);

		status = DBPORT_FileWrite(
					fh,
					DBPORT_MEM_ALIGN (zeros, mem_align_mask),
					num,
					device_type);
		XERR_OK_GO(status);
		status = TBL_CheckTimeout();
		XERR_OK_GO(status);
		len -= num;
	}

	XDEBUG_EXIT_POINT

	return (status);
}

/*===========================================================================*/
XSTATUS DBPORT_FileCopy(
	char *pSrc_file_name,
	char *pDest_file_name,
	XDB_DEVICE_TYPE		src_device_type,
	XDB_DEVICE_TYPE		dest_device_type
)
{
	XDEBUG_DEFINE_FUNC(DBPORT_FileCopy)

	XSTATUS		status = XSTATUS_OK;
	static  XCHAR	*pData = XNULL; /* a buffer for read/write */
	static XULONG 	data_size = 0; /* size of data array */
	static XULONG mem_align_mask = 0; /* XTVFS memory alignment mask */
	static XULONG sector_size = 0; /* XTVFS sector size */
	XULONG		num = 0;
	XULONG 		source_file_size = 0; /* Size of source file */
	DBPORT_FILE_HANDLE src_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	DBPORT_FILE_HANDLE dest_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;

		status = DBPORT_GetFileMemoryAlignment (&mem_align_mask);
		XERR_OK_GO(status);
		status = DBPORT_GetFileSectorSize (&sector_size);
		XERR_OK_GO(status);
#ifdef XTVSER_FEATURE_FOXTEL_EXPANDED_MEMORY_POOL
	data_size = sector_size*200;
#else
	data_size = sector_size*20;
#endif
	/* if this is the first time entring this function */
	if (pData == XNULL) {
	/* Allocate buffer for pData array */
		pData = DBPORT_Calloc((size_t)(data_size + mem_align_mask), 1);
		if (pData == XNULL) {
			XDEBUG_ASSERT_ZERO("Failed to allocate memory");
			XERR_RAISE(status, XDB_ERR_MALLOC_FAILED);
		}
	}

	/* Open both files. */
	status = DBPORT_FileOpen (pSrc_file_name, &src_file_handle, XFALSE, src_device_type);
	XERR_OK_GO(status);
	/* delete destination file in case it already exists */
	status = DBPORT_FileOpen (pDest_file_name, &dest_file_handle, XFALSE, dest_device_type);
	if (status == XSTATUS_OK) {
		DBPORT_FileClose(dest_file_handle, dest_device_type);
		DBPORT_FileDelete (pDest_file_name, dest_device_type);
	}
	status = DBPORT_FileCreate (pDest_file_name, &dest_file_handle, dest_device_type);
	XERR_OK_GO(status);
	status = DBPORT_FileSeek (src_file_handle, 0, src_device_type);
	XERR_OK_GO(status);
	status = DBPORT_FileSeek (dest_file_handle, 0, dest_device_type);
	XERR_OK_GO(status);
	/* get source file size */
	status = DBPORT_FileSize (src_file_handle, &source_file_size, src_device_type);
	XERR_OK_GO(status);

	/* Copy data from source to destination file, sector by sector. */
	while (source_file_size > 0)  {

		num = XMIN(data_size, source_file_size);

		status = DBPORT_FileRead(
					src_file_handle,
					DBPORT_MEM_ALIGN (pData, mem_align_mask),
					num,
					src_device_type);
			XERR_OK_GO(status);

		/* verify that timeout didn't pass */
		status = TBL_CheckTimeout();
		XERR_OK_GO (status);

		status = DBPORT_FileWrite(
			dest_file_handle,
			DBPORT_MEM_ALIGN (pData, mem_align_mask),
			num,
			src_device_type);
			XERR_OK_GO(status);

		source_file_size -= num;

		XDEBUG_LOW_REPORT_2(0u, "File copy num = %d, source_file_size = %d",
			num, source_file_size);
	}

	/* close file handles */
	status = DBPORT_FileClose (src_file_handle, src_device_type);
	XERR_OK_GO(status);
	src_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	status = DBPORT_FileFlush (dest_file_handle, dest_device_type);
	XERR_OK_GO(status);
	status = DBPORT_FileClose (dest_file_handle, dest_device_type);
	XERR_OK_GO(status);
	dest_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;

	XDEBUG_EXIT_POINT;
	/* close files again here, in case of error, to be on the safe side */
	if (src_file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
		DBPORT_FileClose (src_file_handle, src_device_type);
	}
	if (dest_file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
		DBPORT_FileClose (dest_file_handle, dest_device_type);
	}
	return (status);
}/*===========================================================================*/
XSTATUS DBPORT_GetFileSectorSize(XULONG *pSector_size)
{
	XSTATUS stat = XSTATUS_OK;   /* return status */
	XULONG alignment_mask = 0;  /* memory alignment mask - dummy */

	/* returning 4k from here leads to a memory "crunch" because each record of xdb is aligned to this value,
	    so we always return 512 - milindam 04th June 2012 */
#ifdef XTVSER_FEATURE_USE_TMPFS
    /* Sector sizes are not relevant for tmpfs storage*/
    /* A 8 byte alignment is good enough */
    *pSector_size = 8;
#else
#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#ifndef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	stat = XTVFS_RequiredAlignment (&alignment_mask, pSector_size);
	/*XTVFS_RequiredAlignment always returns 512 even if the hard disk is 4k to handle exces memory usage.*/
#else
	*pSector_size = 512;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
#else
	*pSector_size = 512;
#endif
#endif

	return stat;
}

/*===========================================================================*/
XSTATUS DBPORT_GetFileMemoryAlignment(XULONG *pMemory_alignment_mask)
{
	XSTATUS stat = XSTATUS_OK;   /* return status */
	XULONG sector_size = 0;  /* sector size - dummy */

#ifdef XTVSER_FEATURE_USE_TMPFS
    /* when files are stored in tmpfs*/
    /* A 8 byte alignment is good enough */
    *pMemory_alignment_mask = 8;
#else
#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#ifndef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT

	stat = XTVFS_RequiredAlignment (pMemory_alignment_mask, &sector_size);
#else
/*Since sector size is hard coded to 512 even the alignmnet mask is hard coded to (sector_size-1)*/
    *pMemory_alignment_mask = 511;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
#else
	*pMemory_alignment_mask = 32;
#endif
#endif
	return stat;
}

XSTATUS DBPORT_FileIsExist(char *filename, XDB_DEVICE_TYPE device_type, XBOOL* pIsExist)
{
	char pFullName[TBL_MAX_NAME];
	XSTATUS stat = XSTATUS_OK;   /* return status */
	Nboolean isDir = XFALSE;
#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
	DIR *dirp = NULL;
#endif
	DbportGetFullName(filename, device_type, pFullName);
	if(pIsExist == XNULL)
	{
		return XDB_ERR_INVALID_PARAMS;
	}

	*pIsExist = XFALSE;
#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
	stat = SAM_IsDir(XDB_SAM_CLIENT_ID,pFullName,(&isDir));
#else
        stat = XTVFS_IsDir(pFullName, (&isDir));
#endif
	if(stat == XTVFS_SUCCEED)
	{
		*pIsExist = XTRUE;
	}
	else if (stat == XTVFS_E_NOENT)
	{
		stat = X_OK;
	}
#else
	dirp = opendir(filename);
	if( NULL != dirp)
	{
		*pIsExist = XTRUE;
		closedir(dirp); /* close ret val is ignored */
	}
#endif
	return stat;
}

