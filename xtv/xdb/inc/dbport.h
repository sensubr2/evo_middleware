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
 \Purpose: A port layer for high level system services that may tend to change from
	platform to platform. This does not include RTOS functions that are dealt
	with elsewhere.
\*****************************************************************************/

#ifndef _DBPORT_H
#define _DBPORT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef XHANDLE DBPORT_FILE_HANDLE;
/* illegal handle value */
#define DBPORT_FILE_HANDLE_ILLEGAL (0xFFFFFFFF)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* file access API */

XSTATUS DBPORT_FileCreate(char	*filename,DBPORT_FILE_HANDLE *fh, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileOpen(char *filename,DBPORT_FILE_HANDLE *fh,XBOOL failure_is_critical, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileDelete(char *filename, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileRename(char *filename, char *newname, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileClose(DBPORT_FILE_HANDLE	fh, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileWrite(DBPORT_FILE_HANDLE	fh,XCHAR *data, XULONG len, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileRead(DBPORT_FILE_HANDLE	fh,XCHAR *data, XULONG len, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileFlush(DBPORT_FILE_HANDLE	fh, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileSeek(DBPORT_FILE_HANDLE fh, XULONG offset, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileSize(DBPORT_FILE_HANDLE fh, XULONG *size, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileWriteZeros(DBPORT_FILE_HANDLE fh, XULONG len, XDB_DEVICE_TYPE device_type);
XSTATUS DBPORT_FileCopy(char *pSrc_file_name, char *pDest_file_name, XDB_DEVICE_TYPE src_device_type, 
						XDB_DEVICE_TYPE dest_device_type);
XSTATUS DBPORT_FileIsExist(char *filename, XDB_DEVICE_TYPE device_type, XBOOL* pIsExist);

/* File system routines */

/*===========================================================================*/
/** @brief Returns file system sector size.
    @param[out] pSector_size  Sector size.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DBPORT_GetFileSectorSize(XULONG *pSector_size);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns file system memory alignment mask. This mask helps ensuring that
 memory used for writing to the file system is correctly aligned.
    @param[out] pMemory_alignment_mask  Memory alignment mask.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DBPORT_GetFileMemoryAlignment(XULONG *pMemory_alignment_mask);
/*==========================================================================*/

/* memory routines */

void *DBPORT_Calloc(size_t len, size_t num);
void DBPORT_Free(void *ptr);

/* misc routines */

XULONG	DBPORT_CurrentTaskID(void);

/*===========================================================================*/
/** @brief Returns number of system timer ticks per second.
    @return number of ticks.
*/
XULONG DBPORT_GetTicksPerSecond(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns current system time in ticks of system timer
    @return current ticks.
*/
XULONG DBPORT_GetCurrentTicks(void);
/*==========================================================================*/

#endif
